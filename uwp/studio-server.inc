// xAI studio — same-origin web API, console-owned storage and worker.
// Included in api-server.cpp, after the inference and model-pull helpers.

std::mutex g_studio_mutex;
std::atomic<bool> g_studio_busy{false};
std::atomic<bool> g_studio_stop{false};
JsonObject g_studio_job{nullptr};
std::string g_studio_answer, g_studio_reasoning;
uint64_t g_studio_workflow_rev = 1, g_studio_session_rev = 1;
bool g_studio_initialized = false;
constexpr size_t kStudioWorkspaceLimit = 24 * 1024 * 1024;
constexpr size_t kStudioSessionLimit = 64 * 1024 * 1024;

std::string st_str(JsonObject const& o, const wchar_t* name, const wchar_t* fallback = L"") {
    return winrt::to_string(o.GetNamedString(name, fallback));
}
void st_set(JsonObject const& o, const wchar_t* name, std::string_view value) {
    o.Insert(name, JsonValue::CreateStringValue(winrt::to_hstring(value)));
}
void st_num(JsonObject const& o, const wchar_t* name, double value) {
    o.Insert(name, JsonValue::CreateNumberValue(value));
}
void st_bool(JsonObject const& o, const wchar_t* name, bool value) {
    o.Insert(name, JsonValue::CreateBooleanValue(value));
}
std::string st_id() {
    using winrt::Windows::Security::Cryptography::CryptographicBuffer;
    return winrt::to_string(CryptographicBuffer::EncodeToHexString(
        CryptographicBuffer::GenerateRandom(12)));
}
bool st_valid_id(std::string const& id) {
    return !id.empty() && id.size() <= 48 &&
        std::all_of(id.begin(), id.end(), [](unsigned char c) {
            return std::isalnum(c) || c == '_' || c == '-';
        });
}
std::string st_now() {
    const auto t = std::time(nullptr);
    std::tm utc{};
    gmtime_s(&utc, &t);
    char out[32]{};
    std::strftime(out, sizeof(out), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return out;
}
double st_epoch_ms() {
    return static_cast<double>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}
void st_require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
JsonObject st_read(const char* name) {
    auto raw = ::xllama::read_local_file(name);
    if (!raw) return nullptr;
    JsonObject result{nullptr};
    st_require(JsonObject::TryParse(winrt::to_hstring(*raw), result) && result,
               "Invalid saved studio data");
    return result;
}
void st_write(const char* name, JsonObject const& object, size_t limit) {
    auto bytes = winrt::to_string(object.Stringify());
    st_require(bytes.size() <= limit, "Studio storage quota exceeded");
    using namespace winrt::Windows::Storage;
    using namespace winrt::Windows::Security::Cryptography;
    auto folder = ApplicationData::Current().LocalFolder();
    auto temp = folder.CreateFileAsync(winrt::to_hstring(std::string(name) + ".tmp"),
        CreationCollisionOption::ReplaceExisting).get();
    FileIO::WriteBufferAsync(temp, CryptographicBuffer::ConvertStringToBinary(
        winrt::to_hstring(bytes), BinaryStringEncoding::Utf8)).get();
    temp.RenameAsync(winrt::to_hstring(name), NameCollisionOption::ReplaceExisting).get();
}
JsonObject st_sessions() {
    auto root = st_read("studio-sessions.json");
    if (!root) {
        root = JsonObject();
        root.Insert(L"sessions", JsonArray());
    }
    return root;
}
void st_save_sessions(JsonObject const& root) {
    st_write("studio-sessions.json", root, kStudioSessionLimit);
    ++g_studio_session_rev;
}
void st_save_workflows(JsonObject const& root) {
    st_num(root, L"updatedAt", st_epoch_ms());
    st_write("studio-workflows.json", root, kStudioWorkspaceLimit);
    ++g_studio_workflow_rev;
}
JsonObject st_find(JsonArray const& rows, std::string const& id) {
    for (const auto& value : rows) {
        const auto obj = value.GetObject();
        if (st_str(obj, L"id") == id) return obj;
    }
    return nullptr;
}
void st_init_locked() {
    if (g_studio_initialized) return;
    auto library = st_read("studio-workflows.json");
    bool changed = false;
    if (library) {
        for (const auto& item : library.GetNamedArray(L"workflows")) {
            auto workflow = item.GetObject();
            for (const auto& value : workflow.GetNamedArray(L"runs")) {
                auto run = value.GetObject();
                if (st_str(run, L"status") != "running") continue;
                st_set(run, L"status", "stopped");
                st_set(run, L"ended", st_now());
                for (const auto& row : run.GetNamedObject(L"results")) {
                    auto rec = row.Value().GetObject();
                    if (st_str(rec, L"status") == "running") {
                        st_set(rec, L"status", "error");
                        st_set(rec, L"error", "Interrupted by console restart");
                    }
                }
                changed = true;
            }
        }
        if (changed) st_save_workflows(library);
    }
    g_studio_initialized = true;
}

struct StudioGraph {
    std::vector<std::string> order;
    std::unordered_map<std::string, JsonObject> nodes;
    std::unordered_map<std::string, std::string> parent;
    std::unordered_map<std::string, std::vector<std::string>> children;
};
StudioGraph st_graph(JsonObject const& w, bool execute) {
    StudioGraph g;
    const auto nodes = w.GetNamedArray(L"nodes");
    const auto edges = w.GetNamedArray(L"edges");
    st_require(nodes.Size() <= 25 && edges.Size() <= 25, "Workflow too large");
    std::vector<std::string> ids;
    for (const auto& item : nodes) {
        auto n = item.GetObject();
        auto id = st_str(n, L"id"), type = st_str(n, L"type");
        st_require(st_valid_id(id) && !g.nodes.count(id), "Invalid node id");
        st_require(type == "input" || type == "text" || type == "image" || type == "output",
                   "Invalid node type");
        st_require(st_str(n,L"title").size() <= 320 && st_str(n,L"prompt").size() <= 80000 &&
                   st_str(n,L"model").size() <= 512, "Node text too large");
        auto x = n.GetNamedNumber(L"x", 0), y = n.GetNamedNumber(L"y", 0);
        auto temp = n.GetNamedNumber(L"temp", .3);
        st_require(std::isfinite(x) && std::isfinite(y) && std::abs(x)<=1000000 &&
                   std::abs(y)<=1000000 && std::isfinite(temp) && temp>=0 && temp<=2,
                   "Invalid node parameters");
        if (type == "image") {
            auto steps = n.GetNamedNumber(L"steps",1), seed = n.GetNamedNumber(L"seed",0);
            st_require(steps>=1 && steps<=4 && steps==std::floor(steps) &&
                       seed>=0 && seed<=4294967295.0 && seed==std::floor(seed),
                       "Invalid image parameters");
        }
        ids.push_back(id);
        g.nodes.emplace(id,n);
        g.children[id] = {};
    }
    for (const auto& item : edges) {
        auto edge = item.GetObject();
        auto from = st_str(edge,L"from"), to = st_str(edge,L"to");
        st_require(g.nodes.count(from) && g.nodes.count(to) && from!=to &&
                   !g.parent.count(to), "Invalid connection");
        auto ft=st_str(g.nodes.at(from),L"type"), tt=st_str(g.nodes.at(to),L"type");
        st_require(ft!="image" && ft!="output" && tt!="input", "Invalid connection");
        g.parent.emplace(to,from);
        g.children.at(from).push_back(to);
    }
    std::vector<std::string> queue, reachable;
    std::unordered_set<std::string> reach;
    for (const auto& id : ids) if (!g.parent.count(id)) {
        queue.push_back(id);
        if (st_str(g.nodes.at(id),L"type")=="input") reachable.push_back(id);
    }
    for (size_t i=0;i<queue.size();++i)
        for (const auto& child:g.children.at(queue[i])) queue.push_back(child);
    st_require(queue.size()==ids.size(), "Workflow contains a cycle");
    for (size_t i=0;i<reachable.size();++i) if (reach.insert(reachable[i]).second)
        for (const auto& child:g.children.at(reachable[i])) reachable.push_back(child);
    bool action=false;
    for (const auto& id:queue) if (reach.count(id)) {
        g.order.push_back(id);
        auto type=st_str(g.nodes.at(id),L"type");
        if (type=="text" || type=="image") action=true;
    }
    if (execute) st_require(action,"Connect an AI action to the trigger");
    return g;
}
bool st_text_limit(JsonObject const& obj,const wchar_t* name,size_t limit,bool optional=false) {
    if (!obj.HasKey(name)) return optional;
    auto value=obj.GetNamedValue(name);
    return value.ValueType()==JsonValueType::String && winrt::to_string(value.GetString()).size()<=limit;
}
bool st_integer(JsonObject const& obj,const wchar_t* name,double low,double high,bool optional=false) {
    if (!obj.HasKey(name)) return optional;
    auto value=obj.GetNamedValue(name);
    if (value.ValueType()!=JsonValueType::Number) return false;
    auto n=value.GetNumber();
    return std::isfinite(n)&&n>=low&&n<=high&&std::floor(n)==n;
}
void st_validate_runs(JsonArray const& runs) {
    st_require(runs.Size()<=50,"Too many runs");
    std::unordered_set<std::string> ids;
    for (const auto& entry:runs) {
        auto run=entry.GetObject();
        auto id=st_str(run,L"id"),status=st_str(run,L"status");
        st_require(st_valid_id(id)&&ids.insert(id).second&&
            (status=="running"||status=="done"||status=="error"||status=="stopped")&&
            st_text_limit(run,L"started",40)&&st_text_limit(run,L"ended",40,true),
            "Invalid run");
        auto results=run.GetNamedObject(L"results");
        auto assets=run.GetNamedObject(L"assets",JsonObject());
        st_require(results.Size()<=25&&assets.Size()<=25,"Too many run results");
        for (const auto& row:assets) {
            auto key=winrt::to_string(row.Key());
            auto data=winrt::to_string(row.Value().GetString());
            st_require(key.size()==24&&std::all_of(key.begin(),key.end(),[](unsigned char c){return std::isxdigit(c)!=0;})&&
                data.size()<=4*1024*1024&&data.rfind("iVBORw0KGgo",0)==0,"Invalid image asset");
        }
        if (run.HasKey(L"outputNodes")) {
            auto outputs=run.GetNamedArray(L"outputNodes");
            st_require(outputs.Size()<=25,"Too many final results");
            for (const auto& entry:outputs) {
                auto output=entry.GetObject();
                st_require(st_valid_id(st_str(output,L"id"))&&st_text_limit(output,L"title",320),"Invalid final result");
            }
        }
        for (const auto& row:results) {
            auto rec=row.Value().GetObject();
            auto key=winrt::to_string(row.Key()), state=st_str(rec,L"status");
            st_require(st_valid_id(key)&&(state=="running"||state=="done"||state=="error")&&
                st_text_limit(rec,L"output",320000)&&st_text_limit(rec,L"error",8000,true)&&
                st_text_limit(rec,L"requestPrompt",320000,true)&&st_text_limit(rec,L"model",512,true)&&
                st_text_limit(rec,L"title",320,true)&&st_text_limit(rec,L"started",40,true)&&
                st_text_limit(rec,L"finish",80,true)&&
                st_integer(rec,L"http",0,599,true)&&st_integer(rec,L"tokens",0,10000000,true)&&
                std::isfinite(rec.GetNamedNumber(L"ms",0)), "Invalid run result");
            if (rec.HasKey(L"assetId"))
                st_require(assets.HasKey(rec.GetNamedString(L"assetId")),"Missing image asset");
            if (rec.HasKey(L"type")) {
                auto type=st_str(rec,L"type");
                st_require(type=="input"||type=="text"||type=="image"||type=="output","Invalid result type");
            }
        }
    }
}
void st_validate_library(JsonObject const& lib) {
    st_require(lib.GetNamedNumber(L"schema",0)==8, "Invalid workflow library schema");
    auto flows=lib.GetNamedArray(L"workflows");
    st_require(flows.Size()>0 && flows.Size()<=20,"Invalid number of workflows");
    std::unordered_set<std::string> ids;
    for (const auto& item:flows) {
        auto w=item.GetObject();
        auto id=st_str(w,L"id");
        st_require(st_valid_id(id) && ids.insert(id).second &&
                   st_str(w,L"name").size()<=400,"Invalid workflow");
        (void)st_graph(w,false);
        st_validate_runs(w.GetNamedArray(L"runs"));
    }
    st_require(ids.count(st_str(lib,L"active"))!=0,"Unknown active workflow");
}
void st_phase(std::string_view phase, std::string_view model = {}) {
    std::lock_guard<std::mutex> lock(g_studio_mutex);
    st_set(g_studio_job,L"phase",phase);
    st_set(g_studio_job,L"model",model);
    if (phase != "title") {
        g_studio_answer.clear(); g_studio_reasoning.clear();
        if (g_studio_job.HasKey(L"firstMs")) g_studio_job.Remove(L"firstMs");
        st_num(g_studio_job,L"phaseStartedMs",st_epoch_ms());
    }
}
void st_progress(std::string_view content,std::string_view reason) {
    std::lock_guard<std::mutex> lock(g_studio_mutex);
    if ((!content.empty()||!reason.empty())&&!g_studio_job.HasKey(L"firstMs"))
        st_num(g_studio_job,L"firstMs",st_epoch_ms()-g_studio_job.GetNamedNumber(L"phaseStartedMs",st_epoch_ms()));
    if (g_studio_answer.size()+content.size()<=320000) g_studio_answer.append(content);
    if (g_studio_reasoning.size()+reason.size()<=320000) g_studio_reasoning.append(reason);
}
void st_checkpoint(JsonObject const& lib) {
    std::lock_guard<std::mutex> lock(g_studio_mutex);
    st_save_workflows(lib);
}
void st_session_checkpoint(JsonObject const& root) {
    std::lock_guard<std::mutex> lock(g_studio_mutex);
    st_save_sessions(root);
}
JsonObject st_model(std::string const& id) {
    auto root=JsonObject::Parse(winrt::to_hstring(models_json()));
    return st_find(root.GetNamedArray(L"data"),id);
}
JsonObject st_message(std::string_view role,std::string_view content) {
    JsonObject m; st_set(m,L"role",role); st_set(m,L"content",content); return m;
}
JsonObject st_text_payload(std::string const& model,std::string_view prompt,double temp) {
    JsonObject p;
    st_set(p,L"model",model); st_num(p,L"temperature",temp);
    JsonArray messages; messages.Append(st_message("user",prompt));
    p.Insert(L"messages",messages);
    return p;
}
JsonObject st_chat(JsonObject const& payload, bool progress) {
    st_bool(payload,L"stream",false);
    auto model=st_str(payload,L"model");
    auto descriptor=st_model(model);
    st_require(descriptor!=nullptr,"Text model unavailable");
    int ctx=static_cast<int>(descriptor.GetNamedNumber(L"n_ctx",0));
    if (!payload.HasKey(L"max_tokens") && ctx>=32) {
        int estimate=24;
        for (const auto& item:payload.GetNamedArray(L"messages"))
            estimate+=static_cast<int>((st_str(item.GetObject(),L"content").size()+2)/3)+12;
        st_num(payload,L"max_tokens",std::max(std::min(250,ctx/2),
            std::min(ctx-1,ctx-estimate-2)));
    }
    for (int attempt=0;attempt<3;++attempt) {
        st_require(!g_studio_stop.load(),"Stopped");
        const auto body=winrt::to_string(payload.Stringify());
        const auto fields=::xllama::ApiRequestFields::parse(body);
        st_require(fields.ok(),"Invalid chat request");
        auto typed=fields.type_error();
        st_require(typed.empty(),typed.c_str());
        auto context_error=check_context_override(fields);
        st_require(context_error.empty(),context_error.c_str());
        const auto reasoning=::xllama::decide_reasoning(model,
            ::xllama::read_reasoning_fields(body));
        st_require(reasoning.error.empty(),reasoning.error.c_str());
        std::string json;
        const char* status="200 OK";
        {
            auto permit=acquire_compute_job_or_busy();
            st_require(static_cast<bool>(permit),"Inference worker busy");
            auto hub=acquire_hub_or_busy();
            st_require(hub.owns_lock(),"Inference worker busy");
            auto ticket=activity().begin("studio-chat");
            ChatResponse response;
            {
                const KeepAliveAtEnd keep{response};
                json=handle_chat_locked(fields,body,status,ticket,StreamSocket{nullptr},false,
                    response,nullptr,reasoning.thinking,&g_studio_stop,
                    progress ? std::function<void(std::string_view,std::string_view)>(st_progress)
                             : std::function<void(std::string_view,std::string_view)>{});
            }
            record_outcome(ticket,status,json);
        }
        if (http_code(status)==200) {
            auto result=JsonObject::Parse(winrt::to_hstring(json));
            if (payload.HasKey(L"max_tokens"))
                st_num(result,L"studio_budget",payload.GetNamedNumber(L"max_tokens"));
            return result;
        }
        auto error=error_text(json);
        std::smatch m;
        int next=0;
        if (http_code(status)==400 &&
            std::regex_search(error,m,std::regex(R"(needs\s+(\d+)\s+tokens\s+plus\s+\d+\s+for the reply.*?n_ctx\s*(?:=|is)?\s*(\d+))",std::regex::icase)))
            next=std::stoi(m[2])-std::stoi(m[1])-1;
        else if (http_code(status)==400 &&
            std::regex_search(error,m,std::regex(R"(max_tokens must be less than the model context\s*\(n_ctx\s+(\d+)\))",std::regex::icase)))
            next=std::stoi(m[1])-2;
        if (next<1 || next>=payload.GetNamedNumber(L"max_tokens",1e9) || attempt==2)
            throw std::runtime_error(error.empty()?"Text inference failed":error);
        st_num(payload,L"max_tokens",next);
    }
    throw std::runtime_error("Text inference failed");
}
std::string st_chat_answer(JsonObject const& result) {
    return st_str(result.GetNamedArray(L"choices").GetObjectAt(0).GetNamedObject(L"message"),L"content");
}
std::string st_image(std::string_view prompt,double steps,double seed) {
    JsonObject p; st_set(p,L"prompt",prompt); st_num(p,L"steps",steps); st_num(p,L"seed",seed);
    auto permit=acquire_compute_job_or_busy();
    st_require(static_cast<bool>(permit),"Inference worker busy");
    auto hub=acquire_hub_or_busy();
    st_require(hub.owns_lock(),"Inference worker busy");
    st_require(!g_studio_stop.load(),"Stopped");
    auto ticket=activity().begin("studio-image");
    const char* status="200 OK";
    auto json=handle_images_locked(winrt::to_string(p.Stringify()),status,&g_studio_stop);
    record_outcome(ticket,status,json);
    if (http_code(status)!=200) throw std::runtime_error(error_text(json));
    auto result=JsonObject::Parse(winrt::to_hstring(json));
    auto png=st_str(result.GetNamedArray(L"data").GetObjectAt(0),L"b64_json");
    st_require(png.rfind("iVBORw0KGgo",0)==0 && png.size()<=4*1024*1024,"Invalid or oversized PNG");
    return png;
}
std::string st_prompt(std::string prompt,std::string const& input) {
    const std::string marker="{{input}}";
    size_t at=0; bool found=false;
    while ((at=prompt.find(marker,at))!=std::string::npos) {
        found=true; prompt.replace(at,marker.size(),input); at+=input.size();
    }
    if (!found && !input.empty()) prompt+="\n\n"+input;
    return prompt;
}
void st_run_workflow(JsonObject const& request) {
    JsonObject lib{nullptr};
    { std::lock_guard<std::mutex> lock(g_studio_mutex); lib=st_read("studio-workflows.json"); }
    st_require(lib!=nullptr,"Save the workflow first");
    auto w=st_find(lib.GetNamedArray(L"workflows"),st_str(request,L"workflowId"));
    st_require(w!=nullptr,"Unknown workflow");
    auto g=st_graph(w,true);
    auto repeat=request.GetNamedNumber(L"repeat",1);
    st_require(repeat==1||repeat==2||repeat==5||repeat==10||repeat==20||repeat==25,
               "Invalid repeat count");
    auto batch=st_id();
    auto default_model=st_str(request,L"model");
    for (const auto& id:g.order) {
        auto n=g.nodes.at(id);
        if (st_str(n,L"type")=="text") {
            auto model=st_str(n,L"model"); if (model.empty()) model=default_model;
            st_require(st_model(model)!=nullptr,"Workflow text model unavailable");
        }
    }
    for (int i=1;i<=static_cast<int>(repeat)&&!g_studio_stop.load();++i) {
        JsonObject run, results, assets;
        JsonArray outputs;
        auto rid=st_id();
        st_set(run,L"id",rid); st_set(run,L"name",st_str(w,L"name"));
        st_set(run,L"started",st_now()); st_set(run,L"status","running");
        st_set(run,L"batchId",batch); st_num(run,L"batchIndex",i); st_num(run,L"batchTotal",repeat);
        for (const auto& id:g.order) {
            auto n=g.nodes.at(id); auto type=st_str(n,L"type");
            if ((type=="text"||type=="image")&&g.children.at(id).empty()) {
                JsonObject o; st_set(o,L"id",id); st_set(o,L"title",st_str(n,L"title"));
                st_set(o,L"type",type); outputs.Append(o);
            }
        }
        run.Insert(L"outputNodes",outputs); run.Insert(L"results",results); run.Insert(L"assets",assets);
        auto runs=w.GetNamedArray(L"runs"); runs.InsertAt(0,run);
        while (runs.Size()>50) runs.RemoveAtEnd();
        {
            std::lock_guard<std::mutex> lock(g_studio_mutex);
            st_set(g_studio_job,L"runId",rid); st_num(g_studio_job,L"batchIndex",i);
            st_num(g_studio_job,L"batchTotal",repeat); st_num(g_studio_job,L"total",g.order.size());
            st_num(g_studio_job,L"completed",0); st_save_workflows(lib);
        }
        bool failed=false; int completed=0;
        try {
            for (const auto& id:g.order) {
                if (g_studio_stop.load()) break;
                auto n=g.nodes.at(id); auto type=st_str(n,L"type");
                JsonObject rec; st_set(rec,L"status","running"); st_set(rec,L"output","");
                st_set(rec,L"started",st_now()); st_set(rec,L"title",st_str(n,L"title"));
                st_set(rec,L"type",type); st_num(rec,L"ms",0);
                JsonObject source{nullptr};
                if (g.parent.count(id)) {
                    const auto key=winrt::to_hstring(g.parent.at(id));
                    if (results.HasKey(key)) source=results.GetNamedObject(key);
                }
                auto input=source?st_str(source,L"output"):"";
                auto prompt=st_prompt(st_str(n,L"prompt"),input);
                auto model=type=="image"?std::string(::xllama::diffusion::kDiffusionModel):st_str(n,L"model");
                if (type=="text"&&model.empty()) model=default_model;
                auto temp=n.GetNamedNumber(L"temp",.3);
                auto steps=n.GetNamedNumber(L"steps",1), seed=n.GetNamedNumber(L"seed",0);
                if (type=="text"||type=="image") {
                    st_set(rec,L"model",model); st_set(rec,L"requestPrompt",prompt); st_num(rec,L"temp",temp);
                    if (type=="image") { st_num(rec,L"steps",steps); st_num(rec,L"seed",seed); }
                }
                results.Insert(winrt::to_hstring(id),rec);
                st_phase(type,model);
                {
                    std::lock_guard<std::mutex> lock(g_studio_mutex);
                    st_set(g_studio_job,L"nodeId",id); st_save_workflows(lib);
                }
                auto start=ChatClock::now();
                try {
                    if (g.parent.count(id)) st_require(source&&st_str(source,L"status")=="done",
                        "Parent output unavailable");
                    if (type=="input") st_set(rec,L"output",st_str(n,L"prompt"));
                    else if (type=="output") {
                        st_set(rec,L"output",input);
                        if (source&&source.HasKey(L"assetId")) rec.Insert(L"assetId",source.GetNamedValue(L"assetId"));
                    } else if (type=="text") {
                        st_require(!prompt.empty(),"Empty prompt");
                        auto result=st_chat(st_text_payload(model,prompt,temp),true);
                        auto answer=st_chat_answer(result);
                        st_require(!answer.empty(),"Empty model answer");
                        st_set(rec,L"output",answer); st_num(rec,L"http",200);
                        if (result.HasKey(L"usage")) st_num(rec,L"tokens",
                            result.GetNamedObject(L"usage").GetNamedNumber(L"completion_tokens",0));
                        if (result.HasKey(L"studio_budget")) rec.Insert(L"budget",result.GetNamedValue(L"studio_budget"));
                        st_set(rec,L"finish",st_str(result.GetNamedArray(L"choices").GetObjectAt(0),L"finish_reason"));
                    } else if (type=="image") {
                        auto image=st_image(prompt,steps,seed); auto key=st_id();
                        assets.Insert(winrt::to_hstring(key),JsonValue::CreateStringValue(winrt::to_hstring(image)));
                        st_set(rec,L"assetId",key); st_num(rec,L"http",200);
                    }
                    st_require(!g_studio_stop.load(),"Stopped");
                    st_set(rec,L"status","done"); ++completed;
                } catch (const std::exception& e) {
                    failed=true; st_set(rec,L"status","error"); st_set(rec,L"error",e.what());
                } catch (...) {
                    failed=true; st_set(rec,L"status","error"); st_set(rec,L"error","Inference failed");
                }
                st_num(rec,L"ms",std::chrono::duration<double,std::milli>(ChatClock::now()-start).count());
                {
                    std::lock_guard<std::mutex> lock(g_studio_mutex);
                    st_num(g_studio_job,L"completed",completed); st_save_workflows(lib);
                }
            }
        } catch (...) {
            st_set(run,L"status","error"); st_set(run,L"ended",st_now());
            try { st_checkpoint(lib); } catch (...) {}
            throw;
        }
        st_set(run,L"status",g_studio_stop.load()?"stopped":failed?"error":"done");
        st_set(run,L"ended",st_now()); st_checkpoint(lib);
        if (failed&&!g_studio_stop.load()) throw std::runtime_error("One or more workflow branches failed");
    }
}
JsonObject st_get_session(JsonObject const& root,JsonObject const& request,std::string const& type) {
    auto sessions=root.GetNamedArray(L"sessions");
    auto id=st_str(request,L"sessionId");
    st_require(st_valid_id(id),"Invalid session id");
    auto session=st_find(sessions,id);
    if (session) {
        st_require(st_str(session,L"type")==type,"Wrong session type");
        return session;
    }
    session=JsonObject();
    st_set(session,L"id",id); st_set(session,L"type",type);
    auto title=st_str(request,L"title",L"Conversation");
    st_require(title.size()<=400,"Invalid session title");
    st_set(session,L"title",title);
    st_bool(session,L"titleGenerated",false);
    auto first=::xllama::utf8_to_wstring(st_str(request,L"prompt"));
    if (first.size()>600) first.resize(600);
    st_set(session,L"firstPrompt",::xllama::wstring_to_utf8(first));
    st_num(session,L"created",st_epoch_ms()); st_num(session,L"updated",st_epoch_ms());
    session.Insert(type=="chat"?L"messages":L"images",JsonArray());
    sessions.Append(session);
    return session;
}
void st_title(JsonObject const& session,JsonObject const& root,std::string model,std::string const& lang) {
    if (session.GetNamedBoolean(L"titleGenerated",false)||g_studio_stop.load()) return;
    try {
        auto selected=st_model(model);
        auto all=JsonObject::Parse(winrt::to_hstring(models_json())).GetNamedArray(L"data");
        auto suitable=[](JsonObject const& m) {
            if (!m) return false;
            auto caps=m.GetNamedObject(L"capabilities",JsonObject());
            return !caps.GetNamedBoolean(L"embedding",false) &&
                !caps.GetNamedBoolean(L"image",false) &&
                (!caps.GetNamedBoolean(L"reasoning",false)||caps.GetNamedBoolean(L"reasoning_control",false));
        };
        if (!suitable(selected)) for (auto const& v:all) {
            if (suitable(v.GetObject())) { selected=v.GetObject(); break; }
        }
        if (!selected) return;
        model=st_str(selected,L"id");
        auto fp=session.GetNamedString(L"firstPrompt",L"");
        auto prefix=lang=="fr"?"Donne un titre français de 3 à 6 mots. Réponds uniquement par le titre :\n\n":
                                 "Give a 3–6 word English title. Return only the title:\n\n";
        auto p=st_text_payload(model,std::string(prefix)+winrt::to_string(fp),.2);
        auto ctx=selected.GetNamedNumber(L"n_ctx",2048);
        st_num(p,L"max_tokens",std::min(256.0,std::max(1.0,ctx-1)));
        auto caps=selected.GetNamedObject(L"capabilities",JsonObject());
        if (caps.GetNamedBoolean(L"reasoning_control",false)) st_set(p,L"reasoning_effort","none");
        st_phase("title",model);
        auto result=st_chat(p,false); auto answer=st_chat_answer(result);
        auto wide=::xllama::utf8_to_wstring(answer);
        auto pos=wide.find_first_of(L"\r\n"); if (pos!=std::wstring::npos) wide.resize(pos);
        auto begin=wide.find_first_not_of(L" \t\"#*'"); auto end=wide.find_last_not_of(L" \t\"#*'");
        if (begin==std::wstring::npos) return;
        wide=wide.substr(begin,std::min<size_t>(70,end-begin+1));
        if (wide.empty()) return;
        st_set(session,L"title",::xllama::wstring_to_utf8(wide));
        st_bool(session,L"titleGenerated",true); st_num(session,L"updated",st_epoch_ms());
        st_session_checkpoint(root);
    } catch (...) {}
}
void st_run_session(JsonObject const& request,std::string const& type) {
    JsonObject root{nullptr};
    { std::lock_guard<std::mutex> lock(g_studio_mutex); root=st_sessions(); }
    auto session=st_get_session(root,request,type);
    auto prompt=st_str(request,L"prompt"), model=st_str(request,L"model");
    st_require(!prompt.empty() && prompt.size()<=80000,"Invalid prompt");
    auto start=ChatClock::now();
    if (type=="chat") {
        auto messages=session.GetNamedArray(L"messages");
        messages.Append(st_message("user",prompt)); st_num(session,L"updated",st_epoch_ms());
        st_session_checkpoint(root);
        auto temperature=request.GetNamedNumber(L"temperature",.3);
        st_require(std::isfinite(temperature)&&temperature>=0&&temperature<=2,"Invalid temperature");
        auto p=st_text_payload(model,prompt,temperature);
        JsonArray context;
        auto system=st_str(request,L"system");
        st_require(system.size()<=80000,"System prompt too large");
        if (!system.empty()) context.Append(st_message("system",system));
        for (const auto& m:messages) context.Append(m);
        p.Insert(L"messages",context);
        st_phase("text",model);
        auto result=st_chat(p,true);
        auto answer=st_chat_answer(result);
        if (!answer.empty()) messages.Append(st_message("assistant",answer));
        st_num(session,L"updated",st_epoch_ms());
        st_session_checkpoint(root);
        {
            std::lock_guard<std::mutex> lock(g_studio_mutex);
            g_studio_answer=answer;
            g_studio_reasoning=st_str(result.GetNamedArray(L"choices").GetObjectAt(0).GetNamedObject(L"message"),L"reasoning_content");
            if (result.HasKey(L"usage")) g_studio_job.Insert(L"usage",result.GetNamedValue(L"usage"));
            if (result.HasKey(L"studio_budget")) g_studio_job.Insert(L"budget",result.GetNamedValue(L"studio_budget"));
            st_set(g_studio_job,L"finish",st_str(result.GetNamedArray(L"choices").GetObjectAt(0),L"finish_reason"));
        }
    } else {
        st_phase("image",::xllama::diffusion::kDiffusionModel);
        auto steps=request.GetNamedNumber(L"steps",4);
        auto seed=request.HasKey(L"seed")?request.GetNamedNumber(L"seed"):
            static_cast<double>(winrt::Windows::Security::Cryptography::CryptographicBuffer::GenerateRandomNumber());
        st_session_checkpoint(root);
        st_require(steps>=1&&steps<=4&&steps==std::floor(steps)&&seed>=0&&seed<=4294967295.0&&seed==std::floor(seed),"Invalid image parameters");
        auto png=st_image(prompt,steps,seed);
        if (!g_studio_stop.load()) {
            JsonObject item; st_set(item,L"data",png); st_set(item,L"prompt",prompt);
            st_num(item,L"steps",steps); st_num(item,L"seed",seed);
            st_num(item,L"elapsed",std::chrono::duration<double>(ChatClock::now()-start).count());
            session.GetNamedArray(L"images").Append(item); st_num(session,L"updated",st_epoch_ms());
            st_session_checkpoint(root);
        }
    }
    {
        std::lock_guard<std::mutex> lock(g_studio_mutex);
        st_num(g_studio_job,L"elapsed",std::chrono::duration<double>(ChatClock::now()-start).count());
    }
    if (!g_studio_stop.load()) st_title(session,root,model,st_str(request,L"lang",L"en"));
}
void st_run_pull(JsonObject const& request) {
    auto name=::xllama::resolve_pull_model_name(st_str(request,L"model"));
    ::xllama::ManifestTrust trust;
    auto manifest=::xllama::LoadModelManifest(&trust,false);
    auto* entry=::xllama::FindManifestEntry(manifest,::xllama::utf8_to_wstring(name));
    st_require(entry && ::xllama::api_pull_model_allowed(pull_descriptor(*entry,trust)) &&
        pull_entry_loads_as_bundled(*entry,::xllama::LoadModelManifest()),"Model is not a trusted catalogue download");
    auto guard=g_pull_gate.try_acquire();
    st_require(guard.owns_lock(),"Another model download is running");
    st_phase("download",name);
    bool ok=false; std::wstring reason;
    ::xllama::ModelDownloader::DownloadAsync(entry->hf_base_url,
        ::xllama::utf8_to_wstring(::xllama::resolve_local_path("models/"+name)),entry->files,
        winrt::Windows::UI::Core::CoreDispatcher{nullptr},
        [](uint64_t done,uint64_t total) {
            std::lock_guard<std::mutex> lock(g_studio_mutex);
            st_num(g_studio_job,L"completed",static_cast<double>(done));
            st_num(g_studio_job,L"total",static_cast<double>(total));
        },[&](bool success,std::wstring msg) {ok=success;reason=std::move(msg);}).get();
    st_require(ok,::xllama::wstring_to_utf8(reason).c_str());
    st_phase("loading",name);
    auto permit=acquire_compute_job_or_busy();
    st_require(static_cast<bool>(permit),"Downloaded, but inference worker is busy");
    auto& hub=::xllama::session_hub(); std::lock_guard<std::mutex> lock(hub.mtx);
    hub.invalidate_locked(name);
    std::string error;
    auto* loaded=hub.ensure_locked(name,::xllama::CatalogueSessionParams(name),&error,::xllama::SessionOwner::Api);
    st_require(loaded!=nullptr,error.c_str());
}
void st_worker(std::string body) {
    std::string error;
    try {
        winrt::init_apartment();
        auto request=JsonObject::Parse(winrt::to_hstring(body));
        auto kind=st_str(request,L"kind");
        if (kind=="workflow") st_run_workflow(request);
        else if (kind=="chat"||kind=="image") st_run_session(request,kind);
        else if (kind=="pull") st_run_pull(request);
        else throw std::runtime_error("Unknown studio job");
    } catch (winrt::hresult_error const& e) {error=winrt::to_string(e.message());}
      catch (const std::exception& e) {error=e.what();}
      catch (...) {error="Unexpected studio job error";}
    std::lock_guard<std::mutex> lock(g_studio_mutex);
    if (!error.empty() && st_str(g_studio_job,L"kind")=="workflow") {
        try {
            auto lib=st_read("studio-workflows.json");
            if (lib) {
                auto flow=st_find(lib.GetNamedArray(L"workflows"),st_str(g_studio_job,L"workflowId"));
                if (flow) {
                    auto run=st_find(flow.GetNamedArray(L"runs"),st_str(g_studio_job,L"runId"));
                    if (run&&st_str(run,L"status")=="running") {
                        st_set(run,L"status",g_studio_stop.load()?"stopped":"error");
                        st_set(run,L"ended",st_now());
                        for (const auto& row:run.GetNamedObject(L"results")) {
                            auto rec=row.Value().GetObject();
                            if (st_str(rec,L"status")=="running") {
                                st_set(rec,L"status","error");
                                st_set(rec,L"error","Job interrupted; see worker error");
                            }
                        }
                        st_save_workflows(lib);
                    }
                }
            }
        } catch (...) {}
    }
    st_set(g_studio_job,L"status",g_studio_stop.load()?"stopped":error.empty()?"done":"error");
    st_set(g_studio_job,L"error",error);
    st_set(g_studio_job,L"ended",st_now());
    g_studio_busy.store(false);
}
void st_send(StreamSocket const& socket,const char* status,const char* type,std::string const& body) {
    std::string out="HTTP/1.1 "; out+=status;
    out+="\r\nContent-Type: "; out+=type;
    out+="\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nContent-Length: ";
    out+=std::to_string(body.size()); out+="\r\nConnection: close\r\n\r\n"; out+=body;
    write_raw(socket,out);
}
void studio_serve_asset(StreamSocket const& socket,std::string const& path) {
    auto installed=winrt::Windows::ApplicationModel::Package::Current().InstalledPath();
    auto icon=path=="/favicon.svg";
    auto full=winrt::to_string(installed)+ (icon?"\\studio\\favicon.svg":"\\studio\\index.html");
    auto body=read_file_bytes(full);
    st_send(socket,body.empty()?"404 Not Found":"200 OK",
        icon?"image/svg+xml":"text/html; charset=utf-8",body);
}
JsonObject st_status_locked() {
    JsonObject out;
    st_bool(out,L"busy",g_studio_busy.load());
    st_bool(out,L"stopping",g_studio_busy.load()&&g_studio_stop.load());
    st_num(out,L"workflowRevision",static_cast<double>(g_studio_workflow_rev));
    st_num(out,L"sessionRevision",static_cast<double>(g_studio_session_rev));
    if (g_studio_job) {
        auto job=JsonObject::Parse(g_studio_job.Stringify());
        st_set(job,L"answer",::xllama::wstring_to_utf8(::xllama::utf8_to_wstring(g_studio_answer)));
        st_set(job,L"reasoning",::xllama::wstring_to_utf8(::xllama::utf8_to_wstring(g_studio_reasoning)));
        out.Insert(L"job",job);
    } else out.Insert(L"job",JsonValue::CreateNullValue());
    return out;
}
void studio_handle(StreamSocket const& socket,HttpRequest const& req) {
    JsonObject out;
    const char* status="200 OK";
    try {
        st_require(req.method=="POST" && req.studio_request,"Same-origin studio request required");
        auto request=JsonObject::Parse(winrt::to_hstring(req.body));
        auto action=st_str(request,L"action");
        {
            std::lock_guard<std::mutex> lock(g_studio_mutex);
            st_init_locked();
            if (action=="status") out=st_status_locked();
            else if (action=="prefs") {
                auto prefs=st_read("studio-preferences.json");
                out.Insert(L"data",prefs?prefs:JsonObject());
            } else if (action=="prefsSave") {
                auto prefs=st_read("studio-preferences.json");
                if (!prefs) prefs=JsonObject();
                auto delta=request.GetNamedObject(L"data");
                for (const auto& pair:delta) {
                    auto key=pair.Key();
                    auto value=winrt::to_string(pair.Value().GetString());
                    if (key==L"language") st_require(value=="en"||value=="fr","Invalid language");
                    else if (key==L"chat"||key==L"image") st_require(value.empty()||st_valid_id(value),"Invalid session preference");
                    else if (key==L"model") st_require(value.size()<=512,"Invalid model preference");
                    else throw std::runtime_error("Unknown studio preference");
                    prefs.Insert(key,pair.Value());
                }
                st_write("studio-preferences.json",prefs,8192);
            } else if (action=="load") {
                auto lib=st_read("studio-workflows.json");
                if (lib) out.Insert(L"data",lib); else out.Insert(L"data",JsonValue::CreateNullValue());
                st_num(out,L"workflowRevision",static_cast<double>(g_studio_workflow_rev));
            } else if (action=="save") {
                st_require(!g_studio_busy.load(),"Studio is running");
                st_require(request.GetNamedNumber(L"expectedRevision",static_cast<double>(g_studio_workflow_rev))==static_cast<double>(g_studio_workflow_rev),
                           "Workflow changed on Xbox. Reload it before saving.");
                auto data=request.GetNamedObject(L"data");
                st_validate_library(data); st_save_workflows(data);
                st_num(out,L"workflowRevision",static_cast<double>(g_studio_workflow_rev));
            } else if (action=="sessions") {
                out.Insert(L"data",st_sessions().GetNamedArray(L"sessions"));
            } else if (action=="sessionEdit") {
                st_require(!g_studio_busy.load(),"Studio is running");
                auto id=st_str(request,L"sessionId");
                auto operation=st_str(request,L"operation");
                st_require(st_valid_id(id),"Invalid session identifier");
                auto root=st_sessions();
                auto sessions=root.GetNamedArray(L"sessions");
                auto session=st_find(sessions,id);
                st_require(static_cast<bool>(session),"Session not found");
                if (operation=="pin") {
                    st_bool(session,L"pinned",request.GetNamedBoolean(L"pinned"));
                } else if (operation=="rename") {
                    auto title=st_str(request,L"title");
                    st_require(!title.empty()&&title.size()<=400,"Invalid session title");
                    st_set(session,L"title",title);
                    st_bool(session,L"titleGenerated",true);
                } else if (operation=="delete") {
                    JsonArray remaining;
                    for (auto const& item:sessions) {
                        if (st_str(item.GetObject(),L"id")!=id) remaining.Append(item);
                    }
                    root.Insert(L"sessions",remaining);
                } else throw std::runtime_error("Unknown session operation");
                st_save_sessions(root);
                st_num(out,L"sessionRevision",static_cast<double>(g_studio_session_rev));
            } else if (action=="clearImages") {
                st_require(!g_studio_busy.load(),"Studio is running");
                auto root=st_sessions();
                auto session=st_find(root.GetNamedArray(L"sessions"),st_str(request,L"sessionId"));
                if (session&&st_str(session,L"type")=="image") {
                    session.Insert(L"images",JsonArray()); st_num(session,L"updated",st_epoch_ms());
                    st_save_sessions(root);
                }
            } else if (action=="start") {
                st_require(!g_studio_busy.load(),"Studio is running");
                auto kind=st_str(request,L"kind");
                st_require(kind=="workflow"||kind=="chat"||kind=="image"||kind=="pull","Unknown job");
                if (kind=="workflow"&&request.HasKey(L"data")) {
                    st_require(request.GetNamedNumber(L"expectedRevision",static_cast<double>(g_studio_workflow_rev))==static_cast<double>(g_studio_workflow_rev),
                               "Workflow changed on Xbox. Reload it before running.");
                    auto data=request.GetNamedObject(L"data"); st_validate_library(data); st_save_workflows(data);
                }
                g_studio_job=JsonObject(); g_studio_answer.clear(); g_studio_reasoning.clear();
                st_set(g_studio_job,L"id",st_id()); st_set(g_studio_job,L"kind",kind);
                st_set(g_studio_job,L"status","running"); st_set(g_studio_job,L"phase","starting");
                st_set(g_studio_job,L"started",st_now()); st_num(g_studio_job,L"startedMs",st_epoch_ms());
                st_set(g_studio_job,L"model",st_str(request,L"model"));
                st_set(g_studio_job,L"sessionId",st_str(request,L"sessionId"));
                st_set(g_studio_job,L"workflowId",st_str(request,L"workflowId"));
                g_studio_stop.store(false); g_studio_busy.store(true);
                try { std::thread(st_worker,req.body).detach(); }
                catch (...) {g_studio_busy.store(false); g_studio_job=nullptr; throw;}
                out=st_status_locked();
            } else if (action=="stop") {
                if (g_studio_busy.load()&&st_str(g_studio_job,L"kind")!="pull") {
                    g_studio_stop.store(true);
                    if (st_str(g_studio_job,L"phase")=="image")
                        ::xllama::write_local_text("diffuse-cancel.flag","1");
                }
                out=st_status_locked();
            } else throw std::runtime_error("Unknown studio action");
        }
        st_bool(out,L"ok",true);
    } catch (winrt::hresult_error const& e) {
        status="400 Bad Request"; st_bool(out,L"ok",false); st_set(out,L"error",winrt::to_string(e.message()));
    } catch (const std::exception& e) {
        status="400 Bad Request"; st_bool(out,L"ok",false); st_set(out,L"error",e.what());
    } catch (...) {
        status="500 Internal Server Error"; st_bool(out,L"ok",false); st_set(out,L"error","Studio server error");
    }
    st_send(socket,status,"application/json; charset=utf-8",winrt::to_string(out.Stringify()));
}
