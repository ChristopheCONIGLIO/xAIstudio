// Developer Lab: bounded, restartable GGUF benchmark with per-model disk cleanup.
#ifndef XLLAMA_STORE_SKU
constexpr const char* kLabFile = "studio-developer-lab.json";
constexpr size_t kLabQuota = 2 * 1024 * 1024;
constexpr int kLabMinContext = 512;
struct LabModel { const char* repo; const char* file; bool gpu; const char* reference_sha = nullptr; const char* group = nullptr; };
constexpr LabModel kLabLegacyModels[] = {
    {"LiquidAI/LFM2.5-350M-GGUF", "LFM2.5-350M-QAD-Q4_0.gguf", false},
    {"LiquidAI/LFM2.5-1.2B-Instruct-GGUF", "LFM2.5-1.2B-Instruct-QAD-Q4_0.gguf", true},
    {"Qwen/Qwen2.5-Coder-3B-Instruct-GGUF", "qwen2.5-coder-3b-instruct-q4_k_m.gguf", true},
    {"bartowski/Qwen_Qwen3-4B-Instruct-2507-GGUF", "Qwen_Qwen3-4B-Instruct-2507-Q4_K_M.gguf", false},
    {"bartowski/Qwen_Qwen3-4B-Instruct-2507-GGUF", "Qwen_Qwen3-4B-Instruct-2507-Q5_K_M.gguf", false},
    {"tensorblock/Qwen2.5-Coder-3B-Instruct-GGUF", "Qwen2.5-Coder-3B-Instruct-Q8_0.gguf", false},
    {"bartowski/Mistral-7B-Instruct-v0.3-GGUF", "Mistral-7B-Instruct-v0.3-Q3_K_M.gguf", false},
    {"unsloth/LFM2.5-8B-A1B-GGUF", "LFM2.5-8B-A1B-UD-IQ3_S.gguf", false},
    {"unsloth/Qwen3.5-9B-GGUF", "Qwen3.5-9B-Q3_K_M.gguf", false},
    {"bartowski/Mistral-7B-Instruct-v0.3-GGUF", "Mistral-7B-Instruct-v0.3-Q4_K_M.gguf", false},
    {"second-state/Qwen2.5-Coder-7B-Instruct-GGUF", "Qwen2.5-Coder-7B-Instruct-Q4_0.gguf", false}
};
constexpr LabModel kLabDiscoveryModels[] = {
    {"unsloth/Ministral-3-3B-Instruct-2512-GGUF", "Ministral-3-3B-Instruct-2512-Q4_K_M.gguf", true},
    {"unsloth/Qwen3.5-4B-GGUF", "Qwen3.5-4B-Q4_K_M.gguf", false},
    {"unsloth/gemma-4-E4B-it-GGUF", "gemma-4-E4B-it-Q3_K_S.gguf", false}
};
constexpr LabModel kLabModels[] = {
    {"unsloth/Ministral-3-3B-Instruct-2512-GGUF", "Ministral-3-3B-Instruct-2512-Q4_K_M.gguf", true, nullptr, "Initial candidate"},
    {"unsloth/Qwen3.5-4B-GGUF", "Qwen3.5-4B-Q4_K_M.gguf", false, nullptr, "Initial candidate"},
    {"unsloth/gemma-4-E4B-it-GGUF", "gemma-4-E4B-it-Q3_K_S.gguf", false, nullptr, "Initial candidate"},
    {"unsloth/Ministral-3-8B-Instruct-2512-GGUF", "Ministral-3-8B-Instruct-2512-Q3_K_M.gguf", false, nullptr, "Large candidate"},
    {"unsloth/Qwen3-8B-GGUF", "Qwen3-8B-Q3_K_M.gguf", false, nullptr, "Large candidate"},
    {"unsloth/Qwen2.5-Coder-7B-Instruct-GGUF", "Qwen2.5-Coder-7B-Instruct-Q3_K_M.gguf", false, nullptr, "Large candidate"},
    {"unsloth/DeepSeek-R1-0528-Qwen3-8B-GGUF", "DeepSeek-R1-0528-Qwen3-8B-Q3_K_M.gguf", false, nullptr, "Large candidate"},
    {"bartowski/Meta-Llama-3.1-8B-Instruct-GGUF", "Meta-Llama-3.1-8B-Instruct-Q3_K_M.gguf", false, nullptr, "Large candidate"},
    {"bartowski/Mistral-Nemo-Instruct-2407-GGUF", "Mistral-Nemo-Instruct-2407-IQ2_M.gguf", false, nullptr, "Large candidate"},
    {"bartowski/google_gemma-3-12b-it-GGUF", "google_gemma-3-12b-it-IQ2_M.gguf", false, nullptr, "Large candidate"},
    {"unsloth/LFM2.5-8B-A1B-GGUF", "LFM2.5-8B-A1B-UD-IQ3_S.gguf", false, "4a3c682957fa64e4361f651d6a157caaf8f2447bff64167eee0d258c0c937ef4", "Series S reference"},
    {"ibm-granite/granite-4.0-h-tiny-GGUF", "granite-4.0-h-tiny-Q3_K_S.gguf", false, "5ec3f4af77fffead37b09984a97625f0f532f6ae2ead65b5019bce6dd8b4d0cd", "Series S reference"},
    {"unsloth/Phi-4-mini-instruct-GGUF", "Phi-4-mini-instruct-Q4_K_M.gguf", false, "88c00229914083cd112853aab84ed51b87bdf6b9ce42f532d8c85c7c63b1730a", "Series S reference"},
    {"unsloth/gemma-4-E2B-it-GGUF", "gemma-4-E2B-it-Q3_K_S.gguf", false, "80d155f647d3a896669b1d1605b494b97ee9dbd1dcafd27957394134c280d270", "Series S reference"},
    {"LiquidAI/LFM2-2.6B-GGUF", "LFM2-2.6B-Q4_K_M.gguf", false, "384bc877b6c37064982f96885bef69e4475919f5969218ed4e3b9399ae0340df", "Series S reference"},
    {"unsloth/Llama-3.2-3B-Instruct-GGUF", "Llama-3.2-3B-Instruct-Q3_K_S.gguf", false, "81bd392ed38532d17f8be3942ec3237747ccc9d91365e6cc31e060be3f0edac8", "Series S reference"},
    {"unsloth/Qwen3-1.7B-GGUF", "Qwen3-1.7B-Q4_K_M.gguf", false, "b139949c5bd74937ad8ed8c8cf3d9ffb1e99c866c823204dc42c0d91fa181897", "Series S reference"},
    {"unsloth/Qwen2.5-Coder-1.5B-Instruct-GGUF", "Qwen2.5-Coder-1.5B-Instruct-Q4_K_M.gguf", false, "5ecd6f45e137154099741291848db7415b5effa1ae69228f20dacea31dbf5ce4", "Series S reference"},
    {"LiquidAI/LFM2.5-1.2B-Instruct-GGUF", "LFM2.5-1.2B-Instruct-QAD-Q4_0.gguf", true, "bb741ebb106d543e9de114b843a3d3d73d51c74b5801e69da2abde821a0cb3e1", "Series S reference"},
    {"LiquidAI/LFM2.5-350M-GGUF", "LFM2.5-350M-QAD-Q4_0.gguf", false, "3d10b6ab8fc91a919534b9558e266255aca0bbc7f6d015963599aa9e74e05b1d", "Series S reference"}
};
constexpr size_t kLabCount = sizeof(kLabModels) / sizeof(kLabModels[0]);
constexpr size_t kLabDiscoveryCount = sizeof(kLabDiscoveryModels) / sizeof(kLabDiscoveryModels[0]);
constexpr size_t kLabLegacyCount = sizeof(kLabLegacyModels) / sizeof(kLabLegacyModels[0]);
constexpr const char* kLabPreviousFile = "studio-developer-lab-previous.json";

struct LabPlan { const LabModel* models; size_t count; };
LabPlan lab_plan(JsonObject const& state) {
    auto version=state.GetNamedNumber(L"version",0);
    if(version==1) return {kLabLegacyModels,kLabLegacyCount};
    if(version==2) return {kLabDiscoveryModels,kLabDiscoveryCount};
    st_require(version==3||version==4,"Unsupported Developer Lab journal version");
    return {kLabModels,kLabCount};
}

JsonObject lab_new() {
    JsonObject state;
    st_num(state,L"version",4);
    st_set(state,L"suite","Discovery and Series S reference");
    st_set(state,L"campaign",st_id());
    st_set(state,L"status","ready");
    st_set(state,L"phase","idle");
    st_num(state,L"nextIndex",0);
    st_num(state,L"activeIndex",-1);
    st_set(state,L"ownedDir","");
    JsonArray rows;
    for (const auto& model:kLabModels) {
        JsonObject row;
        st_set(row,L"repo",model.repo);
        st_set(row,L"file",model.file);
        st_set(row,L"status","pending");
        st_bool(row,L"gpuEligible",model.gpu);
        if(model.group) st_set(row,L"group",model.group);
        if(model.reference_sha) st_set(row,L"referenceSha256",model.reference_sha);
        row.Insert(L"attempts",JsonArray());
        rows.Append(row);
    }
    state.Insert(L"models",rows);
    return state;
}
JsonObject lab_read() {
    auto state=st_read(kLabFile);
    if (!state) return lab_new();
    auto plan=lab_plan(state);
    auto rows=state.GetNamedArray(L"models");
    st_require(rows.Size()==plan.count,"Invalid Developer Lab journal length");
    for(size_t i=0;i<plan.count;++i){
        auto row=rows.GetObjectAt(static_cast<uint32_t>(i));
        st_require(st_str(row,L"repo")==plan.models[i].repo &&
                   st_str(row,L"file")==plan.models[i].file,"Invalid Developer Lab model identity");
    }
    return state;
}
void lab_save_locked(JsonObject const& state) {
    st_set(state,L"updated",st_now());
    st_write(kLabFile,state,kLabQuota);
}
void lab_save(JsonObject const& state) {
    std::lock_guard<std::mutex> lock(g_studio_mutex);
    lab_save_locked(state);
}
void lab_phase(JsonObject const& state,std::string_view phase,std::string_view model={}) {
    st_set(state,L"phase",phase);
    lab_save(state);
    if (phase=="download") {
        std::lock_guard<std::mutex> lock(g_studio_mutex);
        st_num(g_studio_job,L"completed",0);
        st_num(g_studio_job,L"total",0);
    }
    st_phase(phase,model);
}
void lab_cleanup(JsonObject const& state) {
    auto active=static_cast<int>(state.GetNamedNumber(L"activeIndex",-1));
    auto plan=lab_plan(state);
    if(active<0||active>=static_cast<int>(plan.count))return;
    auto row=state.GetNamedArray(L"models").GetObjectAt(static_cast<uint32_t>(active));
    auto id=st_str(row,L"modelId"),sha=st_str(row,L"sha256");
    auto filename=std::string(plan.models[active].file);
    try {
        auto permit=acquire_compute_job_or_busy();st_require(static_cast<bool>(permit),"Inference worker busy during cleanup");
        auto lock=acquire_hub_or_busy();st_require(lock.owns_lock(),"Inference worker busy during cleanup");
        auto gate=::xllama::ModelDownloader::WriterGate().try_acquire();st_require(gate.owns_lock(),"Model writer busy during cleanup");
        auto& hub=::xllama::session_hub();
        if(!id.empty()){
            st_require(st_valid_id(id)&&st_hex(sha,64)&&st_hf_file(filename),"Invalid benchmark cleanup identity");
            auto manifest=::xllama::LoadModelManifest();
            auto entry=::xllama::FindManifestEntry(manifest,::xllama::utf8_to_wstring(id));
            bool matches=false;
            if(entry&&entry->kind==L"gguf")for(auto const& f:entry->files)
                if(::xllama::wstring_to_utf8(f.filename)==filename&&::xllama::wstring_to_utf8(f.sha256)==sha)matches=true;
            st_require(matches||(!entry&&id=="hf-"+sha.substr(0,32)),"Benchmark model metadata changed; cleanup refused");
            auto dir=std::filesystem::path(::xllama::resolve_local_path("models/"+id));
            auto file=dir/::xllama::utf8_to_wstring(filename);
            bool local=true;
            if(row.GetNamedBoolean(L"reused",false)){
                auto resolved=std::filesystem::path(::xllama::resolve_model_path(id))/::xllama::utf8_to_wstring(filename);
                std::error_code compare;
                local=std::filesystem::equivalent(resolved,file,compare)&&!compare;
            }
            if(local){
                if(hub.model==id)hub.reset_locked();
                std::error_code ec;
                bool deleted=std::filesystem::remove(file,ec);st_require(!ec,"Could not remove benchmark model file");
                for(auto const& suffix:{L".part",L".previous"}){
                    std::filesystem::remove(dir/(::xllama::utf8_to_wstring(filename)+suffix),ec);st_require(!ec,"Could not remove benchmark staging file");
                }
                std::filesystem::remove(dir/L".complete",ec);st_require(!ec,"Could not clear model completion marker");
                st_bool(row,L"modelDeleted",deleted);
                st_set(row,L"cleanup","Local model file removed or already absent; catalogue retained");
            }else{
                st_set(row,L"cleanup","External or bundled model retained");
            }
        }
        auto owned=st_str(state,L"ownedDir");
        if(!owned.empty()){
            st_require(owned.rfind("lab-",0)==0&&st_hex(owned.substr(4),24),"Invalid legacy lab-owned path");
            std::error_code ec;
            std::filesystem::remove_all(std::filesystem::path(::xllama::resolve_local_path("models/"+owned)),ec);
            st_require(!ec,"Could not remove legacy lab files");
            st_set(state,L"ownedDir","");
        }
    }catch(winrt::hresult_error const& ex){st_set(row,L"cleanupError",winrt::to_string(ex.message()));}
    catch(std::exception const& ex){st_set(row,L"cleanupError",ex.what());}
    catch(...){st_set(row,L"cleanupError","Unexpected cleanup failure");}
    lab_save(state);
}
std::string lab_model_path(JsonObject const& state,JsonObject const& row,LabModel const& model) {
    JsonObject selected{nullptr};
    for (const auto& item:st_hf_files(model.repo)) {
        auto candidate=item.GetObject();
        auto name=st_str(candidate,L"filename");
        if (name==model.file) {selected=candidate;break;}
    }
    st_require(static_cast<bool>(selected),"Exact GGUF unavailable or exceeds the 4.6 GB file limit");
    auto sha=st_str(selected,L"sha256"), revision=st_str(selected,L"revision");
    auto size=static_cast<uint64_t>(selected.GetNamedNumber(L"size_bytes"));
    st_require(st_hex(sha,64)&&st_hex(revision,40)&&size>0&&size<=kStudioModelMax,"Invalid model metadata");
    if(model.reference_sha) st_require(sha==model.reference_sha,
        "Hugging Face GGUF changed from the upstream reference SHA-256; comparison refused");
    st_set(row,L"sha256",sha);
    st_set(row,L"revision",revision);
    st_num(row,L"sizeBytes",static_cast<double>(size));
    for (const auto& e : ::xllama::LoadModelManifest()) {
        if (e.kind!=L"gguf") continue;
        for (const auto& f:e.files) {
            if (::xllama::wstring_to_utf8(f.sha256)!=sha ||
                ::xllama::wstring_to_utf8(f.filename)!=model.file) continue;
            if (!::xllama::IsModelProvisioned(e.name,{f.filename})) continue;
            auto id=::xllama::wstring_to_utf8(e.name);
            auto path=std::filesystem::path(::xllama::resolve_model_path(id))/f.filename;
            std::error_code ec;
            if (std::filesystem::file_size(path,ec)!=size || ec) continue;
            st_bool(row,L"reused",true);
            st_set(row,L"modelId",id);
            lab_save(state);
            return path.string();
        }
    }
    auto id=st_str(selected,L"id");
    st_require(id=="hf-"+sha.substr(0,32),"Invalid persistent model identifier");
    st_bool(row,L"reused",false);
    st_set(row,L"modelId",id);
    lab_phase(state,"download",model.file);
    auto manifest=::xllama::LoadModelManifest();
    auto existing=::xllama::FindManifestEntry(manifest,::xllama::utf8_to_wstring(id));
    if (existing) {
        st_require(existing->kind==L"gguf"&&existing->files.size()==1&&
                   ::xllama::wstring_to_utf8(existing->files.front().filename)==model.file&&
                   ::xllama::wstring_to_utf8(existing->files.front().sha256)==sha,
                   "Existing model identifier has different metadata");
        st_download(*existing,true);
    } else {
        st_bool(selected,L"confirmed",true);
        st_hf_import(selected);
    }
    auto path=std::filesystem::path(::xllama::resolve_local_path("models/"+id))/::xllama::utf8_to_wstring(model.file);
    std::error_code ec;
    auto installedSize=std::filesystem::file_size(path,ec);
    st_require(!ec&&installedSize==size,"Persistent model file missing or incomplete");
    st_require(::xllama::IsModelProvisioned(::xllama::utf8_to_wstring(id),{::xllama::utf8_to_wstring(model.file)}),
               "Persistent model is not provisioned");
    lab_save(state);
    return path.string();
}
bool lab_trial(JsonObject const& state,JsonObject const& row,std::string const& path,
               int requested,int gpu) {
    JsonObject trial;
    st_num(trial,L"requestedContext",requested);
    st_num(trial,L"requestedGpuLayers",gpu);
    st_set(trial,L"status","running");
    st_set(trial,L"protocol","filled-context-v1");
    st_set(trial,L"started",st_now());
    row.GetNamedArray(L"attempts").Append(trial);
    lab_phase(state,"estimate",st_str(row,L"file"));
    bool success=false;
    try {
        st_require(!g_studio_stop.load(),"Stopped");
        auto permit=acquire_compute_job_or_busy();
        st_require(static_cast<bool>(permit),"Inference worker busy");
        auto lock=acquire_hub_or_busy();
        st_require(lock.owns_lock(),"Inference worker busy");
        auto& hub=::xllama::session_hub();
        hub.reset_locked();
        ::xllama::SessionParams params;
        params.model_path=path;
        params.backend=::xllama::Backend::LlamaCpp;
        params.n_ctx=requested;
        params.n_gpu_layers=gpu;
        params.n_batch=256;
        params.n_ubatch=128;
        params.prefix_snapshots=false;
        std::string err;
        auto budget=::xllama::app_memory_limit_mb();
        auto baseline=::xllama::working_set_mb();
        st_num(trial,L"appLimitMB",budget);
        st_num(trial,L"baselineMB",baseline);
        st_set(trial,L"stage","admission");
        st_require(budget>0 && baseline>0,"Memory budget unavailable; refusing unattended allocation");
        auto estimate=::xllama::Session::estimate_memory(params,&err);
        st_require(estimate.has_value(),err.empty()?"Memory estimate unavailable":err.c_str());
        st_num(trial,L"estimatedHostMB",estimate->host_mb());
        st_num(trial,L"estimatedDeviceMB",estimate->device_mb);
        auto video=::xllama::gpu_mem_info();
        if (video.available) {
            st_num(trial,L"gpuBudgetMB",video.budget_mb);
            st_num(trial,L"gpuBeforeMB",video.current_mb);
        }
        if (gpu) st_require(video.available&&video.budget_mb>0,"GPU budget unavailable");
        auto verdict=::xllama::admit_session_memory(*estimate,requested,baseline,budget,video.current_mb,video.budget_mb);
        st_require(verdict.ok,verdict.message.c_str());
        st_require(baseline<budget && estimate->host_mb()<budget-baseline &&
                   budget-baseline-estimate->host_mb()>=256,"Lab safety margin (256 MB) would be exceeded");
        st_set(trial,L"stage","load");
        lab_phase(state,"load",st_str(row,L"file"));
        auto begin=std::chrono::steady_clock::now();
        auto session=::xllama::Session::create(params,&err);
        st_require(static_cast<bool>(session),err.empty()?"Session creation failed":err.c_str());
        st_num(trial,L"loadMs",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
        auto sample=::xllama::working_set_mb();
        st_num(trial,L"loadedMB",sample);
        auto fmt=::xllama::chat_format_for(st_str(row,L"file"),false);
        ::xllama::GenerateParams gp;
        const int actual=session->context_length();
        st_num(trial,L"actualContext",actual);
        st_set(trial,L"stage","prepare");
        lab_phase(state,"prepare",st_str(row,L"file"));
        st_require(actual>=kLabMinContext,"Model context below minimum");
        const int target=static_cast<int>(static_cast<int64_t>(actual)*85/100);
        const int minimum=static_cast<int>((static_cast<int64_t>(actual)*80+99)/100);
        const int ceiling=std::min(actual-64,target+std::max(8,actual/100));
        const std::string first="cobalt-729", middle="amber-416";
        std::string filler;
        std::vector<size_t> ends{0};
        auto render=[&](size_t lines){
            auto split=ends[lines/2];
            std::string user="Reference A = "+first+"\n";
            user.append(filler,0,split);
            user+="\nReference B = "+middle+"\n";
            user.append(filler,split,ends[lines]-split);
            user+="\nReturn only JSON with fields a, b, code. Copy Reference A into a and Reference B into b. Code must be a JavaScript function add(a,b) returning a+b. No markdown.";
            return fmt.render_prompt("",{},user);
        };
        auto extend=[&](size_t n){
            while(ends.size()<=n){
                st_require(!g_studio_stop.load(),"Stopped");
                auto i=ends.size();
                filler+="Record "+std::to_string(i)+": a workshop stores numbered objects, checks their dimensions, then archives a short report.\n";
                ends.push_back(filler.size());
            }
        };
        size_t lo=0,hi=16;
        int count=0;
        for(;;){
            extend(hi);
            count=session->count_tokens(render(hi));
            st_require(count>0,"Tokenizer failed");
            if(count>=target)break;
            lo=hi;
            st_require(hi<=static_cast<size_t>(actual),"Prompt sizing failed");
            hi*=2;
        }
        while(lo+1<hi){
            auto mid=lo+(hi-lo)/2;
            auto n=session->count_tokens(render(mid));
            st_require(n>0,"Tokenizer failed");
            if(n<=target)lo=mid;else hi=mid;
        }
        gp.prompt=render(lo);
        count=session->count_tokens(gp.prompt);
        st_require(count>=minimum&&count<=ceiling,"Could not fill at least 80% of context safely");
        gp.stop_sequences=fmt.stop_sequences;
        gp.n_predict=std::min(256,actual-count-4);
        gp.temperature=0.1f;
        gp.seed=42;
        gp.abort_flag=&g_studio_stop;
        gp.stall_timeout_s=180;
        st_num(trial,L"promptTokensEstimated",count);
        st_num(trial,L"targetFillPercent",85);
        st_num(trial,L"generationBudget",gp.n_predict);
        st_num(trial,L"expectedPromptFillPercent",100.0*count/actual);
        st_set(trial,L"stage","generate");
        unsigned sampledTokens=0;
        gp.on_token=[&](std::string_view){if((sampledTokens++%16)==0)sample=std::max(sample,::xllama::working_set_mb());};
        lab_phase(state,"generate",st_str(row,L"file"));
        auto result=session->generate(gp);
        sample=std::max(sample,::xllama::working_set_mb());
        st_num(trial,L"actualContext",actual);
        st_num(trial,L"promptTokens",result.n_prompt);
        st_num(trial,L"promptFillPercent",100.0*result.n_prompt/actual);
        st_num(trial,L"generatedTokens",result.n_eval);
        st_num(trial,L"remainingAfterPrompt",std::max(0,actual-result.n_prompt));
        st_num(trial,L"remainingAfterReply",std::max(0,actual-result.n_prompt-result.n_eval));
        st_num(trial,L"sampledWorkingSetMB",sample);
        st_num(trial,L"processPeakMB",result.peak_ws_mb);
        st_num(trial,L"actualGpuMB",result.gpu_mem_mb);
        st_num(trial,L"prefillMs",result.t_p_eval_ms);
        st_num(trial,L"decodeMs",result.t_eval_ms);
        if (result.t_eval_ms>0) st_num(trial,L"tokensPerSecond",1000.0*result.n_eval/result.t_eval_ms);
        st_num(trial,L"reportedGpuLayers",result.gpu_layers);
        if (result.d3d12_prefill) st_num(trial,L"gpuPrefillDispatches",result.d3d12_prefill->dispatches);
        if (result.d3d12_decode) st_num(trial,L"gpuDecodeDispatches",result.d3d12_decode->dispatches);
        st_bool(trial,L"tokenLimit",result.hit_token_limit(gp.n_predict));
        auto answer=fmt.postprocess_output(result.output_text);
        JsonObject parsed{nullptr};
        bool valid=JsonObject::TryParse(winrt::to_hstring(answer),parsed)&&parsed&&parsed.HasKey(L"code");
        st_bool(trial,L"validJson",valid);
        bool code=false;
        if (valid) {
            try {
                auto source=st_str(parsed,L"code");
                code=std::regex_match(source,std::regex(R"(\s*function\s+add\s*\(\s*a\s*,\s*b\s*\)\s*\{\s*return\s+a\s*\+\s*b\s*;?\s*\}\s*)"));
            } catch (...) {}
        }
        st_bool(trial,L"codeShapePass",code);
        bool recall=false;
        if(valid){try{recall=st_str(parsed,L"a")==first&&st_str(parsed,L"b")==middle;}catch(...) {}}
        st_bool(trial,L"recallPass",recall);
        st_require(!g_studio_stop.load(),"Stopped");
        st_require(result.success && result.n_eval>0 && actual>0,
            result.error_msg.empty()?"Generation failed":result.error_msg.c_str());
        st_require(result.n_prompt>=minimum&&result.n_prompt==count&&result.n_prompt+result.n_eval<=actual,
                   "Full prompt was not processed at the required occupancy");
        success=true;
        st_bool(trial,L"contextStressPass",true);
        st_set(trial,L"stage","complete");
        st_set(trial,L"status",actual<requested?"capped":"passed");
        if (gpu && (!result.d3d12_decode || result.d3d12_decode->dispatches==0))
            st_set(trial,L"status","gpu-unverified");
    } catch (winrt::hresult_error const& e) {
        st_set(trial,L"error",winrt::to_string(e.message()));
    } catch (std::exception const& e) {
        st_set(trial,L"error",e.what());
    } catch (...) {
        st_set(trial,L"error","Unexpected trial failure");
    }
    if (!success) st_set(trial,L"status",g_studio_stop.load()?"stopped":"failed");
    st_set(trial,L"ended",st_now());
    if (!gpu && success) {
        auto best=row.GetNamedNumber(L"maxStressContext",0);
        auto maxCtx=std::max(best,trial.GetNamedNumber(L"actualContext",0));
        st_num(row,L"maxStressContext",maxCtx);
        st_num(row,L"maxContext",maxCtx);
    }
    lab_save(state);
    return success && trial.GetNamedNumber(L"actualContext",0)>=requested;
}
void lab_run(JsonObject const& state) {
    auto rows=state.GetNamedArray(L"models");
    auto plan=lab_plan(state);
    int next=static_cast<int>(state.GetNamedNumber(L"nextIndex",0));
    int active=static_cast<int>(state.GetNamedNumber(L"activeIndex",-1));
    st_require(next>=0&&next<=static_cast<int>(plan.count),"Invalid lab checkpoint");
    if (active>=0) {
        st_require(active==next&&active<static_cast<int>(plan.count),"Invalid interrupted checkpoint");
        auto row=rows.GetObjectAt(static_cast<uint32_t>(active));
        for (const auto& item:row.GetNamedArray(L"attempts")) {
            auto attempt=item.GetObject();
            if (st_str(attempt,L"status")=="running") {
                st_set(attempt,L"status","interrupted");
                st_set(attempt,L"error","Previous process ended before this trial completed");
            }
        }
        st_set(row,L"status","interrupted");
        st_set(row,L"error","Previous process interrupted; model skipped to avoid a crash loop");
        lab_phase(state,"recover",st_str(row,L"file"));
        lab_cleanup(state);
        st_num(state,L"activeIndex",-1);
        st_num(state,L"nextIndex",++next);
        lab_save(state);
    }
    for (int i=next;i<static_cast<int>(plan.count)&&!g_studio_stop.load();++i) {
        auto row=rows.GetObjectAt(static_cast<uint32_t>(i));
        const auto& model=plan.models[i];
        st_num(state,L"activeIndex",i);
        st_num(state,L"nextIndex",i);
        st_set(row,L"status","running");
        lab_phase(state,"resolve",model.file);
        try {
            auto path=lab_model_path(state,row,model);
            int failed=0;
            for (int ctx=kLabMinContext;!g_studio_stop.load();) {
                if(!lab_trial(state,row,path,ctx,0)){
                    auto attempts=row.GetNamedArray(L"attempts");
                    auto last=attempts.GetObjectAt(attempts.Size()-1);
                    if(st_str(last,L"status")!="capped")failed=ctx;
                    break;
                }
                if(ctx>1073741823)break;
                ctx*=2;
            }
            auto maxCtx=static_cast<int>(row.GetNamedNumber(L"maxStressContext",0));
            while(!g_studio_stop.load()&&maxCtx>=512&&failed-maxCtx>1024){
                int mid=maxCtx+(failed-maxCtx)/2;
                if(lab_trial(state,row,path,mid,0)){
                    maxCtx=static_cast<int>(row.GetNamedNumber(L"maxStressContext",0));
                }else{
                    auto attempts=row.GetNamedArray(L"attempts");
                    if(st_str(attempts.GetObjectAt(attempts.Size()-1),L"status")=="capped")break;
                    failed=mid;
                }
            }
            maxCtx=static_cast<int>(row.GetNamedNumber(L"maxStressContext",0));
            if (model.gpu&&maxCtx>=512&&!g_studio_stop.load())
                lab_trial(state,row,path,std::min(maxCtx,2048),99);
            st_set(row,L"status",g_studio_stop.load()?"stopped":maxCtx>0?"tested":"failed");
        } catch (winrt::hresult_error const& e) {
            st_set(row,L"status","failed");st_set(row,L"error",winrt::to_string(e.message()));
        } catch (std::exception const& e) {
            st_set(row,L"status","failed");st_set(row,L"error",e.what());
        } catch (...) {
            st_set(row,L"status","failed");st_set(row,L"error","Unexpected model error");
        }
        lab_phase(state,"cleanup",model.file);
        lab_cleanup(state);
        st_num(state,L"activeIndex",-1);
        st_num(state,L"nextIndex",i+1);
        lab_save(state);
    }
    st_set(state,L"status",g_studio_stop.load()?"stopped":"done");
    st_set(state,L"phase","idle");
    st_set(state,L"ended",st_now());
    lab_save(state);
}
void lab_worker() {
    std::string error;
    JsonObject state{nullptr};
    try {
        winrt::init_apartment();
        {std::lock_guard<std::mutex> lock(g_studio_mutex);state=lab_read();}
        lab_run(state);
    } catch (winrt::hresult_error const& e) {error=winrt::to_string(e.message());}
      catch (std::exception const& e) {error=e.what();}
      catch (...) {error="Unexpected lab error";}
    std::lock_guard<std::mutex> lock(g_studio_mutex);
    if (!error.empty()&&state) {
        try {
            st_set(state,L"status","paused");
            st_set(state,L"error",error);
            lab_save_locked(state);
        } catch (...) {}
    }
    st_set(g_studio_job,L"status",error.empty()?(g_studio_stop.load()?"stopped":"done"):"error");
    st_set(g_studio_job,L"error",error);
    g_studio_busy.store(false);
}
void lab_launch_locked(JsonObject const& state) {
    st_require(!g_studio_busy.load()&&!g_studio_github_connecting,"Xbox is busy");
    st_set(state,L"status","running");
    st_set(state,L"error","");
    if (!state.HasKey(L"started")) st_set(state,L"started",st_now());
    lab_save_locked(state);
    g_studio_job=JsonObject();
    st_set(g_studio_job,L"id",st_id());
    st_set(g_studio_job,L"kind","lab");
    st_set(g_studio_job,L"status","running");
    st_set(g_studio_job,L"phase","starting");
    g_studio_stop.store(false);
    g_studio_busy.store(true);
    try {std::thread(lab_worker).detach();}
    catch (...) {g_studio_busy.store(false);g_studio_job=nullptr;throw;}
}
void lab_resume_on_start() {
    try {
        std::thread([] {
            try {
                winrt::init_apartment();
                std::lock_guard<std::mutex> lock(g_studio_mutex);
                if (g_studio_busy.load()) return;
                auto state=st_read(kLabFile);
                if (state&&st_str(state,L"status")=="running") lab_launch_locked(state);
            } catch (...) {::xllama::log_output("[core117] Developer Lab recovery deferred\n");}
        }).detach();
    } catch (...) {::xllama::log_output("[core117] Developer Lab startup worker unavailable\n");}
}
JsonObject lab_status_locked() {
    auto state=lab_read();
    st_bool(state,L"workerActive",g_studio_busy.load()&&g_studio_job&&st_str(g_studio_job,L"kind")=="lab");
    st_bool(state,L"xboxBusy",g_studio_busy.load());
    st_bool(state,L"stopRequested",g_studio_stop.load()&&g_studio_busy.load());
    st_num(state,L"currentMemoryMB",::xllama::working_set_mb());
    st_num(state,L"memoryLimitMB",::xllama::app_memory_limit_mb());
    st_num(state,L"nextCampaignModels",kLabCount);
    st_bool(state,L"hasPrevious",static_cast<bool>(::xllama::read_local_file(kLabPreviousFile)));
    if (g_studio_job&&st_str(g_studio_job,L"kind")=="lab") {
        st_num(state,L"downloadDone",g_studio_job.GetNamedNumber(L"completed",0));
        st_num(state,L"downloadTotal",g_studio_job.GetNamedNumber(L"total",0));
    }
    return state;
}
#endif
