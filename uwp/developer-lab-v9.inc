// V9: allocation-only search, then bounded short tests on each actual backend.
constexpr const wchar_t* kLab9Fields[]={L"context",L"workingContext",L"ramMB",L"prefill",L"decode",L"recall",L"mcpSystem",L"mcpUser",L"mcpNative",L"agents",L"coding",L"durationSec"};

JsonObject lab9_result(int gpu) {
    JsonObject result;
    st_set(result,L"status","pending");
    st_num(result,L"requestedGpuLayers",gpu);
    for(auto key:kLab9Fields)st_set(result,key,"PENDING");
    result.Insert(L"tests",JsonObject());
    result.Insert(L"codingDetails",JsonArray());
    return result;
}
JsonObject lab9_results(JsonObject const& row) {
    if(!row.HasKey(L"backendResults")){
        JsonObject out;
        out.Insert(L"cpu",lab9_result(0));
        out.Insert(L"gpu",lab9_result(99));
        row.Insert(L"backendResults",out);
    }
    return row.GetNamedObject(L"backendResults");
}
bool lab9_terminal(JsonObject const& result) {
    auto s=st_str(result,L"status");
    return s=="tested"||s=="failed";
}
void lab9_fill(JsonObject const& result,const char* status,bool all=false) {
    for(auto key:kLab9Fields){
        auto v=result.GetNamedValue(key);
        if(all||(v.ValueType()==JsonValueType::String&&(v.GetString()==L"PENDING"||v.GetString()==L"RUNNING")))
            st_set(result,key,status);
    }
}
void lab9_fail(JsonObject const& result,std::string const& error) {
    st_set(result,L"status","failed");
    st_set(result,L"error",error);
    lab9_fill(result,"KO");
}
double lab9_seconds(std::chrono::steady_clock::time_point begin) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
}
struct Lab9Deadline {
    std::atomic<bool> abort{false},done{false},timeout{false};
    std::thread worker;
    explicit Lab9Deadline(int seconds):worker([this,seconds]{
        auto until=std::chrono::steady_clock::now()+std::chrono::seconds(seconds);
        while(!done.load()){
            if(g_studio_stop.load()){abort.store(true);break;}
            if(std::chrono::steady_clock::now()>=until){timeout.store(true);abort.store(true);break;}
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }){}
    ~Lab9Deadline(){done.store(true);if(worker.joinable())worker.join();}
};
void lab9_backend(JsonObject const& state,JsonObject const& row,JsonObject const& result,std::string const& path,int gpu,int cap) {
    using namespace ::xllama;
    const auto begin=std::chrono::steady_clock::now();
    const auto filename=st_str(row,L"file");
    st_set(result,L"status","running");
    st_set(result,L"started",st_now());
    st_num(state,L"activeBackend",gpu);
    JsonObject event{nullptr};
    auto eventStart=[&](int requested,const char* kind){
        event=JsonObject();
        st_num(event,L"requestedContext",requested);
        st_num(event,L"requestedGpuLayers",gpu);
        st_set(event,L"protocol","allocation-v9");
        st_set(event,L"kind",kind);
        st_set(event,L"status","running");
        st_set(event,L"started",st_now());
        row.GetNamedArray(L"attempts").Append(event);
        st_num(result,L"lastRequested",requested);
        lab_phase(state,kind,filename);
    };
    auto eventEnd=[&](const char* status,std::string const& error=std::string()){
        if(!event)return;
        st_set(event,L"status",status);
        if(!error.empty())st_set(event,L"error",error);
        st_set(event,L"ended",st_now());
        lab_save(state);
        event=nullptr;
    };
    bool backendVerified=!gpu;
    try {
        st_require(!g_studio_stop.load(),"Stopped");
        auto permit=acquire_compute_job_or_busy();
        st_require(static_cast<bool>(permit),"Inference worker busy");
        auto lock=acquire_hub_or_busy();
        st_require(lock.owns_lock(),"Inference worker busy");
        session_hub().reset_locked();
        SessionParams params;
        params.model_path=path;
        params.backend=Backend::LlamaCpp;
        params.n_gpu_layers=gpu;
        params.n_batch=256;
        params.n_ubatch=128;
        params.prefix_snapshots=false;
        std::string err;
        const auto budget=app_memory_limit_mb(),baseline=working_set_mb();
        const auto video=gpu_mem_info();
        st_require(budget>0&&baseline>0,"Memory budget unavailable");
        if(gpu)st_require(video.available&&video.budget_mb>0,"GPU budget unavailable");
        st_num(result,L"appLimitMB",budget);
        st_num(result,L"baselineMB",baseline);
        auto allocate=[&](int ctx)->std::unique_ptr<Session>{
            if(g_studio_stop.load())return {};
            eventStart(ctx,"allocate");
            params.n_ctx=ctx;err.clear();
            try{
                auto s=Session::create(params,&err);
                st_require(static_cast<bool>(s),err.empty()?"Session allocation failed":err.c_str());
                st_require(s->context_length()>=kLabMinContext,"Allocated context below minimum");
                auto used=working_set_mb();
                st_require(used>0&&used<=budget,"Actual allocation exceeds app memory limit");
                st_num(event,L"actualContext",s->context_length());
                st_num(event,L"loadedMB",used);
                eventEnd("passed");return s;
            }catch(std::exception const& e){eventEnd("failed",e.what());return {};}
            catch(winrt::hresult_error const& e){eventEnd("failed",winrt::to_string(e.message()));return {};}
        };
        // Probe real allocations sequentially; never retain two models in memory.
        cap=std::max(kLabMinContext,std::min(kLabMaxContext,cap));
        int good=0,bad=0,next=kLabMinContext;
        int requested=0;
        std::unique_ptr<Session> session;
        while(!g_studio_stop.load()){
            auto trial=allocate(next);
            if(trial){
                good=next;
                if(next==cap){requested=next;session=std::move(trial);break;}
                trial.reset();
                next=std::min(cap,next*2);
            }else{bad=next;break;}
        }
        while(good&&bad-good>1024&&!g_studio_stop.load()){
            int mid=good+(bad-good)/2;
            auto trial=allocate(mid);
            if(trial){good=mid;trial.reset();}else bad=mid;
        }
        if(!session&&good&&!g_studio_stop.load()){
            requested=good;
            session=allocate(requested);
        }
        st_require(!g_studio_stop.load(),"Stopped");
        st_require(static_cast<bool>(session),"No real session allocation succeeded");
        const int allocated=session->context_length();
        st_num(result,L"context",allocated);
        st_num(result,L"allocatedRequest",requested);
        auto fmt=chat_format_for(filename,false);
        std::string probeError;
        bool usable=false;
        while(!g_studio_stop.load()){
            if(session){
                eventStart(requested,"inference-probe");
                try{
                    GenerateParams q;
                    q.prompt=fmt.render_prompt("",{},"Reply with the word Hello.");
                    q.stop_sequences=fmt.stop_sequences;
                    q.n_predict=8;
                    q.temperature=0.1f;q.seed=42;q.stall_timeout_s=60;
                    if(model_supports_reasoning_budget(filename))q.reasoning_budget=0;
                    Lab9Deadline timer(90);q.abort_flag=&timer.abort;
                    auto out=session->generate(q);
                    st_require(!timer.timeout.load(),"TIMEOUT");
                    st_require(!g_studio_stop.load(),"Stopped");
                    st_require(out.success&&out.n_eval>0,"Inference probe generation failed");
                    if(gpu)st_require(out.d3d12_decode&&out.d3d12_decode->dispatches>0,"GPU decode dispatches not observed");
                    eventEnd("passed");usable=true;break;
                }catch(winrt::hresult_error const& e){probeError=winrt::to_string(e.message());eventEnd("failed",probeError);}
                catch(std::exception const& e){probeError=e.what();eventEnd("failed",probeError);}
                catch(...){probeError="Unexpected inference probe failure";eventEnd("failed",probeError);}
                session.reset();
            }
            if(requested<=kLabMinContext)break;
            requested=std::max(kLabMinContext,requested-1024);
            session=allocate(requested);
        }
        st_require(!g_studio_stop.load(),"Stopped");
        if(!usable)throw std::runtime_error("No working inference context: "+probeError);
        const int actual=session->context_length();
        st_num(result,L"workingContext",actual);
        st_num(result,L"ramMB",working_set_mb());
        auto tests=result.GetNamedObject(L"tests");
        auto run=[&](wchar_t const* key,const char* phase,auto fn){
            if(g_studio_stop.load())return;
            JsonObject d;st_set(d,L"status","RUNNING");tests.Insert(key,d);
            st_set(result,key,"RUNNING");
            lab_phase(state,phase,filename);
            auto started=std::chrono::steady_clock::now();
            try{fn(d);st_set(d,L"status","OK");}
            catch(winrt::hresult_error const& e){auto reason=winrt::to_string(e.message());st_set(d,L"error",reason);st_set(d,L"status",reason=="TIMEOUT"?"TIMEOUT":"KO");st_set(result,key,reason=="TIMEOUT"?"TIMEOUT":"KO");}
            catch(std::exception const& e){auto reason=std::string(e.what());st_set(d,L"error",reason);st_set(d,L"status",reason=="TIMEOUT"?"TIMEOUT":"KO");st_set(result,key,reason=="TIMEOUT"?"TIMEOUT":"KO");}
            catch(...){st_set(d,L"error","Unexpected test error");st_set(d,L"status","KO");st_set(result,key,"KO");}
            st_num(d,L"seconds",lab9_seconds(started));
            lab_save(state);
        };
        auto generate=[&](GenerateParams q,int limit,int seconds){
            st_require(!g_studio_stop.load(),"Stopped");
            auto n=session->count_tokens(q.prompt);
            st_require(n>0&&n+16<actual,"Insufficient allocated context for test prompt");
            q.n_predict=std::min(limit,actual-n-4);
            q.temperature=0.1f;q.seed=42;q.stall_timeout_s=60;
            if(model_supports_reasoning_budget(filename))q.reasoning_budget=0;
            Lab9Deadline timer(seconds);q.abort_flag=&timer.abort;
            auto out=session->generate(q);
            st_require(!timer.timeout.load(),"TIMEOUT");
            st_require(!g_studio_stop.load(),"Stopped");
            st_require(out.success&&out.n_eval>0,"Generation failed");
            if(gpu)st_require(out.d3d12_decode&&out.d3d12_decode->dispatches>0,"GPU decode dispatches not observed");
            return out;
        };
        auto ask=[&](std::string const& system,std::string const& user,int limit){
            GenerateParams q;
            q.prompt=fmt.render_prompt(system,{},user);
            q.stop_sequences=fmt.stop_sequences;
            auto out=generate(std::move(q),limit,120);
            return st_split_thinking(fmt.postprocess_output(out.output_text)).answer;
        };
        eventStart(requested,"short-tests");
        st_set(result,L"decode","RUNNING");
        run(L"prefill","performance",[&](JsonObject const& d){
            GenerateParams q;
            q.prompt=fmt.render_prompt("",{},"A small puzzle game is designed for keyboard, controller and touch input. Its levels are played in a grid of rooms connected by doors. Each room has a distinct color, a clear label and one challenge. The player can restart the current room, undo a move, pause without losing progress and change the input mapping. The game has an optional tutorial, readable instructions, a high contrast mode, audio cues that can be muted, and a visual replacement for important sounds. A room is completed by collecting a key and reaching the exit. Challenges become more difficult gradually. The game should provide clear feedback when an action is invalid. Based on this scenario, write a numbered list of twenty additional practical accessibility and usability ideas. Use one short sentence per item. Start with item 1.");
            q.stop_sequences=fmt.stop_sequences;
            auto out=generate(std::move(q),96,150);
            backendVerified=true;
            st_num(d,L"promptTokens",out.n_prompt);
            st_num(d,L"generatedTokens",out.n_eval);
            st_num(d,L"prefillMs",out.t_p_eval_ms);
            st_num(d,L"decodeMs",out.t_eval_ms);
            st_num(d,L"gpuLayers",out.gpu_layers);
            if(out.d3d12_decode)st_num(d,L"gpuDecodeDispatches",out.d3d12_decode->dispatches);
            st_num(d,L"gpuMB",out.gpu_mem_mb);
            st_num(result,L"ramMB",working_set_mb());
            st_set(d,L"answer",out.output_text.substr(0,4096));
            if(out.t_p_eval_ms>0&&out.n_prompt>0)st_num(result,L"prefill",1000.0*out.n_prompt/out.t_p_eval_ms);else st_set(result,L"prefill","KO");
            if(out.t_eval_ms>0&&out.n_eval>0)st_num(result,L"decode",1000.0*out.n_eval/out.t_eval_ms);else st_set(result,L"decode","KO");
        });
        auto perf=result.GetNamedValue(L"decode");
        if(perf.ValueType()==JsonValueType::String&&perf.GetString()==L"RUNNING"){
            auto d=tests.GetNamedObject(L"prefill");
            st_set(result,L"decode",st_str(d,L"status")=="TIMEOUT"?"TIMEOUT":"KO");
        }
        if(perf.ValueType()==JsonValueType::String)throw std::runtime_error("Performance generation failed; see performance test details");
        if(gpu&&!backendVerified)throw std::runtime_error("GPU execution could not be verified; see performance test");
        run(L"recall","recall",[&](JsonObject const& d){
            auto answer=ask("","Reference A is cobalt-729. A workshop stores tools, checks dimensions, and records the result. Reference B is amber-416. The archive is indexed by date. Return only A and B in that order.",64);
            st_set(d,L"answer",answer.substr(0,4096));
            bool pass=answer.find("cobalt-729")!=std::string::npos&&answer.find("amber-416")!=std::string::npos&&answer.find("cobalt-729")<answer.find("amber-416");
            st_set(result,L"recall",pass?"OK":"KO");
            st_require(pass,"Recall values incorrect");
        });
        const bool dedicated=fmt.system_style==SystemStyle::DedicatedTurn&&!fmt.system_tag.empty();
        auto tools=lab_mcp_tools();
        bool native=false;
        try{native=session->resident_llama_model()&&chat_template_renders_tools(gguf_chat_template(path));}catch(...){}
        st_bool(result,L"mcpNativeAvailable",native);
        st_bool(result,L"mcpDedicatedSystem",dedicated);
        auto nativeAsk=[&](std::string const& system,std::string const& user,int limit){
            std::vector<ChatMessage> messages;
            ChatMessage first;
            if(dedicated){first.role=ChatRole::System;first.content=system;messages.push_back(first);}
            ChatMessage task;task.role=ChatRole::User;task.content=dedicated?user:system+"\n"+user;messages.push_back(task);
            auto rendered=render_tool_prompt(session->resident_llama_model(),false,"",messages,tools,ToolChoice::Auto,"");
            st_require(rendered.ok,rendered.error.c_str());
            GenerateParams q;q.prompt=std::move(rendered.prompt);q.stop_sequences=std::move(rendered.stop_sequences);
            q.preserved_tokens=std::move(rendered.preserved_tokens);q.grammar=std::move(rendered.grammar);
            const int prediction=std::min(limit,actual-session->count_tokens(q.prompt)-4);
            auto out=generate(std::move(q),limit,120);
            auto parsed=parse_tool_generation(session->resident_llama_model(),false,"",messages,tools,ToolChoice::Auto,"",out.output_text,out.hit_token_limit(prediction));
            st_require(!parsed.parser_threw&&parsed.calls.size()==1&&parsed.calls.front().complete,"No single complete native tool call");
            JsonObject call;st_set(call,L"name",parsed.calls.front().name);
            call.Insert(L"arguments",JsonObject::Parse(winrt::to_hstring(parsed.calls.front().arguments)));
            return winrt::to_string(call.Stringify());
        };
        result.Insert(L"mcpModes",JsonArray());
        result.Insert(L"mcpAgentsModes",JsonArray());
        std::string bestMode="user";int best=-1;
        auto mcpTest=[&](wchar_t const* key,const char* phase,std::string mode,bool supported){
            run(key,phase,[&](JsonObject const& d){
                st_require(supported,"Tool calling mode unavailable");
                std::function<std::string(std::string const&,std::string const&,int)> fn=mode.rfind("native/",0)==0?
                    std::function<std::string(std::string const&,std::string const&,int)>(nativeAsk):
                    std::function<std::string(std::string const&,std::string const&,int)>(ask);
                int score=lab_mcp(result,false,mode,fn);
                st_num(result,key,score);st_num(d,L"score",score);st_set(d,L"mode",mode);
                if(score>=best){best=score;bestMode=mode;}
            });
        };
        mcpTest(L"mcpSystem","mcp-system","system",dedicated);
        mcpTest(L"mcpUser","mcp-user","user",true);
        mcpTest(L"mcpNative","mcp-native",dedicated?"native/system":"native/user",native);
        run(L"agents","mcp-agents",[&](JsonObject const& d){
            std::function<std::string(std::string const&,std::string const&,int)> fn=bestMode.rfind("native/",0)==0?
                std::function<std::string(std::string const&,std::string const&,int)>(nativeAsk):
                std::function<std::string(std::string const&,std::string const&,int)>(ask);
            int score=lab_mcp(result,true,bestMode,fn);
            st_num(result,L"agents",score);st_num(d,L"score",score);st_set(d,L"mode",bestMode);
        });
        run(L"coding","coding",[&](JsonObject const& d){
            const auto& suite=::core117::labjs::exercises();
            auto details=result.GetNamedArray(L"codingDetails");
            int passed=0;
            for(size_t i=0;i<suite.size()&&!g_studio_stop.load();++i){
                auto const& exercise=suite[i];
                JsonObject item;
                st_num(item,L"level",i+1);st_set(item,L"title",exercise.title);st_set(item,L"status","RUNNING");
                st_set(item,L"spec",exercise.spec);st_set(item,L"buggy",exercise.buggy);
                details.Append(item);st_num(d,L"currentExercise",i+1);
                lab_phase(state,"coding-"+std::to_string(i+1),filename);
                auto start=std::chrono::steady_clock::now();
                try{
                    auto answer=ask("","Fix the following JavaScript function. Use ES5.1 syntax (var, normal functions), no regex, no external libraries. Return only the corrected function named solve. Requirements: "+std::string(exercise.spec)+"\n"+exercise.buggy,512);
                    st_set(item,L"answer",answer.substr(0,8192));
                    auto checks=::core117::labjs::evaluate(exercise,answer);
                    JsonArray cases;
                    int good=0;
                    for(size_t j=0;j<checks.size();++j){
                        JsonObject c;st_num(c,L"case",j+1);
                        st_bool(c,L"pass",checks[j].pass);st_set(c,L"error",checks[j].error);
                        st_set(c,L"input",exercise.cases[j].args);st_set(c,L"expected",exercise.cases[j].expected);
                        if(checks[j].pass)++good;cases.Append(c);
                    }
                    item.Insert(L"cases",cases);st_num(item,L"passedCases",good);st_num(item,L"totalCases",checks.size());
                    bool pass=good==static_cast<int>(checks.size())&&!checks.empty();
                    st_set(item,L"status",pass?"OK":"KO");if(pass)++passed;
                }catch(winrt::hresult_error const& e){auto reason=winrt::to_string(e.message());st_set(item,L"error",reason);st_set(item,L"status",reason=="TIMEOUT"?"TIMEOUT":"KO");}
                catch(std::exception const& e){auto reason=std::string(e.what());st_set(item,L"error",reason);st_set(item,L"status",reason=="TIMEOUT"?"TIMEOUT":"KO");}
                catch(...){st_set(item,L"status","KO");st_set(item,L"error","Unexpected exercise error");}
                st_num(item,L"seconds",lab9_seconds(start));st_num(d,L"passedSoFar",passed);
                lab_save(state);
            }
            if(!g_studio_stop.load())st_num(result,L"coding",passed);
            st_num(d,L"score",passed);st_num(d,L"total",suite.size());
        });
        eventEnd(g_studio_stop.load()?"stopped":"passed");
        if(g_studio_stop.load()){
            st_set(result,L"status","stopped");lab9_fill(result,"STOPPED");
        }else{
            lab9_fill(result,"KO");st_set(result,L"status","tested");
        }
    }catch(winrt::hresult_error const& e){
        auto reason=winrt::to_string(e.message());eventEnd("failed",reason);
        if(g_studio_stop.load()){st_set(result,L"status","stopped");lab9_fill(result,"STOPPED");}else lab9_fail(result,reason);
    }catch(std::exception const& e){
        eventEnd("failed",e.what());
        if(g_studio_stop.load()){st_set(result,L"status","stopped");lab9_fill(result,"STOPPED");}else lab9_fail(result,e.what());
    }catch(...){eventEnd("failed","Unexpected backend failure");lab9_fail(result,"Unexpected backend failure");}
    if(st_str(result,L"status")!="failed")st_num(result,L"durationSec",lab9_seconds(begin));
    st_set(result,L"ended",st_now());
    lab_save(state);
}

void lab9_run(JsonObject const& state){
    auto rows=state.GetNamedArray(L"models");
    auto plan=lab_plan(state);
    int next=static_cast<int>(state.GetNamedNumber(L"nextIndex",0));
    st_require(next>=0&&next<=static_cast<int>(plan.count),"Invalid lab checkpoint");
    for(int i=next;i<static_cast<int>(plan.count)&&!g_studio_stop.load();++i){
        auto row=rows.GetObjectAt(static_cast<uint32_t>(i));
        auto results=lab9_results(row);
        auto const& model=plan.models[i];
        st_num(state,L"activeIndex",i);st_num(state,L"nextIndex",i);
        st_set(row,L"status","running");
        for(auto const& item:row.GetNamedArray(L"attempts")){
            auto t=item.GetObject();
            if(st_str(t,L"status")=="running"){st_set(t,L"status","interrupted");st_set(t,L"error","Previous process ended before this trial completed");st_set(t,L"ended",st_now());}
        }
        for(int gpu:{0,99}){
            const wchar_t* key=gpu?L"gpu":L"cpu";
            auto r=results.GetNamedObject(key);
            if(st_str(r,L"status")=="running"){
                if(r.GetNamedNumber(L"recoveryCount",0)>=1)lab9_fail(r,"Interrupted twice; avoiding crash loop");
                else{
                    auto retry=lab9_result(gpu);
                    st_num(retry,L"recoveryCount",1);
                    st_num(retry,L"recoveryCap",std::max(kLabMinContext,static_cast<int>(r.GetNamedNumber(L"lastRequested",kLabMinContext))/2));
                    st_set(retry,L"recoveryNote","Recovered interrupted backend with reduced allocation ceiling");
                    results.Insert(key,retry);
                }
            }else if(st_str(r,L"status")=="stopped"){
                auto retry=lab9_result(gpu);
                st_num(retry,L"recoveryCount",r.GetNamedNumber(L"recoveryCount",0));
                st_num(retry,L"recoveryCap",r.GetNamedNumber(L"recoveryCap",kLabMaxContext));
                results.Insert(key,retry);
            }
        }
        lab_phase(state,"resolve",model.file);
        try{
            if(!lab9_terminal(results.GetNamedObject(L"cpu"))||!lab9_terminal(results.GetNamedObject(L"gpu"))){
                auto path=lab_model_path(state,row,model);
                for(int gpu:{0,99}){
                    auto r=results.GetNamedObject(gpu?L"gpu":L"cpu");
                    if(!g_studio_stop.load()&&!lab9_terminal(r))
                        lab9_backend(state,row,r,path,gpu,static_cast<int>(r.GetNamedNumber(L"recoveryCap",kLabMaxContext)));
                }
            }
        }catch(winrt::hresult_error const& e){auto reason=winrt::to_string(e.message());if(!g_studio_stop.load())for(auto key:{L"cpu",L"gpu"}){auto r=results.GetNamedObject(key);if(!lab9_terminal(r))lab9_fail(r,reason);}}
        catch(std::exception const& e){if(!g_studio_stop.load())for(auto key:{L"cpu",L"gpu"}){auto r=results.GetNamedObject(key);if(!lab9_terminal(r))lab9_fail(r,e.what());}}
        catch(...){if(!g_studio_stop.load())for(auto key:{L"cpu",L"gpu"}){auto r=results.GetNamedObject(key);if(!lab9_terminal(r))lab9_fail(r,"Model resolution failed");}}
        if(g_studio_stop.load()){st_set(row,L"status","stopped");lab_save(state);break;}
        auto cpu=results.GetNamedObject(L"cpu"),gpu=results.GetNamedObject(L"gpu");
        st_set(row,L"status",st_str(cpu,L"status")=="tested"||st_str(gpu,L"status")=="tested"?"tested":"failed");
        lab_phase(state,"cleanup",model.file);
        if(row.GetNamedBoolean(L"reused",false))st_set(row,L"cleanup","Pre-existing installed model retained");
        else lab_cleanup(state);
        st_num(state,L"activeIndex",-1);st_num(state,L"activeBackend",-1);
        st_num(state,L"nextIndex",i+1);lab_save(state);
    }
    st_set(state,L"status",g_studio_stop.load()?"stopped":"done");
    st_set(state,L"phase","idle");st_set(state,L"ended",st_now());lab_save(state);
}
