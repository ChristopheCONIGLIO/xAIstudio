#pragma once
#include <string_view>
namespace xllama {
struct StudioVerifiedModel {
    const wchar_t* repo;
    const wchar_t* file;
    int cpu;
    int gpu;
    int allocated;
    constexpr int context() const { return cpu > gpu ? cpu : gpu; }
    constexpr int layers() const { return gpu > 0 && gpu >= cpu && std::wstring_view(file) != L"LFM2.5-350M-QAD-Q4_0.gguf" ? 99 : 0; }
};
// Core117 final V9 export, 2026-12-05; zero means no successful decode.
inline constexpr StudioVerifiedModel kStudioVerifiedModels[] = {
    {L"unsloth/Qwen3.5-9B-GGUF", L"Qwen3.5-9B-Q3_K_S.gguf", 0, 0, 16384},
    {L"LiquidAI/LFM3-1.7B-GGUF", L"LFM3-1.7B-Q8_0.gguf", 135168, 0, 135168},
    {L"bartowski/MiniCPM5-2B-GGUF", L"MiniCPM5-2B-Q4_K_M.gguf", 76800, 76800, 76800},
    {L"bartowski/allenai_SERA-8B-GGUF", L"allenai_SERA-8B-Q3_K_S.gguf", 8192, 8192, 8192},
    {L"unsloth/Ministral-3-3B-Instruct-2512-GGUF", L"Ministral-3-3B-Instruct-2512-Q4_K_M.gguf", 26624, 26624, 26624},
    {L"unsloth/Qwen3.5-4B-GGUF", L"Qwen3.5-4B-Q4_K_M.gguf", 0, 33280, 64512},
    {L"unsloth/gemma-4-E4B-it-GGUF", L"gemma-4-E4B-it-Q3_K_S.gguf", 11264, 0, 12288},
    {L"unsloth/Ministral-3-8B-Instruct-2512-GGUF", L"Ministral-3-8B-Instruct-2512-Q3_K_M.gguf", 5120, 5120, 5120},
    {L"unsloth/Qwen3-8B-GGUF", L"Qwen3-8B-Q3_K_M.gguf", 5120, 5120, 5120},
    {L"unsloth/Qwen2.5-Coder-7B-Instruct-GGUF", L"Qwen2.5-Coder-7B-Instruct-Q3_K_M.gguf", 0, 20480, 20480},
    {L"unsloth/DeepSeek-R1-0528-Qwen3-8B-GGUF", L"DeepSeek-R1-0528-Qwen3-8B-Q3_K_M.gguf", 5120, 0, 5120},
    {L"bartowski/Meta-Llama-3.1-8B-Instruct-GGUF", L"Meta-Llama-3.1-8B-Instruct-Q3_K_M.gguf", 7168, 7168, 7168},
    {L"bartowski/Mistral-Nemo-Instruct-2407-GGUF", L"Mistral-Nemo-Instruct-2407-IQ2_M.gguf", 3072, 3072, 3072},
    {L"bartowski/google_gemma-3-12b-it-GGUF", L"google_gemma-3-12b-it-IQ2_M.gguf", 1024, 0, 1024},
    {L"unsloth/LFM2.5-8B-A1B-GGUF", L"LFM2.5-8B-A1B-UD-IQ3_S.gguf", 0, 0, 0},
    {L"ibm-granite/granite-4.0-h-tiny-GGUF", L"granite-4.0-h-tiny-Q3_K_S.gguf", 229376, 222208, 229376},
    {L"unsloth/Phi-4-mini-instruct-GGUF", L"Phi-4-mini-instruct-Q4_K_M.gguf", 18432, 18432, 18432},
    {L"unsloth/gemma-4-E2B-it-GGUF", L"gemma-4-E2B-it-Q3_K_S.gguf", 118784, 0, 119808},
    {L"LiquidAI/LFM2-2.6B-GGUF", L"LFM2-2.6B-Q4_K_M.gguf", 128000, 128000, 128000},
    {L"unsloth/Llama-3.2-3B-Instruct-GGUF", L"Llama-3.2-3B-Instruct-Q3_K_S.gguf", 29696, 29696, 29696},
    {L"unsloth/Qwen3-1.7B-GGUF", L"Qwen3-1.7B-Q4_K_M.gguf", 32768, 33792, 33792},
    {L"unsloth/Qwen2.5-Coder-1.5B-Instruct-GGUF", L"Qwen2.5-Coder-1.5B-Instruct-Q4_K_M.gguf", 32768, 32768, 32768},
    {L"LiquidAI/LFM2.5-1.2B-Instruct-GGUF", L"LFM2.5-1.2B-Instruct-QAD-Q4_0.gguf", 128000, 128000, 128000},
    {L"LiquidAI/LFM2.5-350M-GGUF", L"LFM2.5-350M-QAD-Q4_0.gguf", 128000, 128000, 128000},
};
inline const StudioVerifiedModel* studio_verified_model(std::wstring_view repo, std::wstring_view file) {
    for (const auto& m : kStudioVerifiedModels)
        if (repo == m.repo && file == m.file) return &m;
    return nullptr;
}
} // namespace xllama
