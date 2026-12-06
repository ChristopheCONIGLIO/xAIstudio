# xAI Studio — Xbox experimentation log

Living record of experiments, observed results, limitations and next steps for
running local AI on Xbox. This is not a performance benchmark or a release
changelog. Results reported by the project maintainer on Xbox Series X are
distinguished from upstream xllama measurements and unverified hypotheses.

## 2026-11-30 to 2026-12-02 — Initial integration and console tests

### Environment

- Xbox Series X, 16 GB physical unified memory, Developer Mode, UWP.
- xAI Studio uses the xllama inference engine and a console-hosted web interface.
- Current practical UWP Game memory budget: approximately 5 GB, not the full
  physical memory. The actual allocation limit and peak usage on this console
  still need to be recorded.
- Local inference, with the browser acting as a remote control surface.

### Text models

| Model | Quantization | Observed on Series X |
| --- | --- | --- |
| LFM2.5 350M | QAD-Q4_0 | Chat works |
| LFM2.5 8B-A1B MoE | UD-IQ3_S (3.57 GB file) | Chat works; workflow improvement failed |
| Mistral 7B Instruct v0.3 | Q3_K_M | Works |
| Mistral 7B Instruct v0.3 | Q4_K_M | Works; context creation also failed during testing |
| Qwen3.5 9B | Q3_K_S | Failed to create context |

These are qualitative maintainer-reported observations, not repeated benchmark
runs. The Mistral failures are not yet attributed to a specific quantization
or allocation. Successful loading does not guarantee reliable long-context
generation or correct structured output. An 8B MoE model is not equivalent to
an 8B dense model in active parameters or computation.

### Speech and image

| Experiment | Status |
| --- | --- |
| Whisper speech-to-text | Validated on console |
| Local text-to-speech | Validated on console |
| Whisper anti-repetition fallback from xllama | Integrated; regression test pending |
| Audio workflow blocks | Integrated; full chained workflow test pending |
| Image generation | Console validation pending |

Exact speech model variants, latency, accuracy, and peak memory were not
recorded in these tests. No image-generation performance claim is made.

### GitHub autonomous workflow

Goal: connect local model generation to repository read/write operations,
including automatic file names, additions, updates and explicit deletions.

- Private repository connection initially failed with HTTP 409 because the
  repository was not initialized. Initializing the branch resolved the blocker.
- The console successfully generated a tic-tac-toe project and committed it
  to GitHub. Repository content was subsequently read into the next AI node.
- The subsequent improvement node failed with
  `Invalid or incomplete model output; no commit` using LFM2.5 8B-A1B.
  A similar failure was reported with another model.
- The failed output was not committed. The initial project remains on GitHub.
- End-to-end autonomous improvement, multifile deletion and repeated loops
  remain unvalidated. No claim is made that the generated game is bug-free.

Reference build: [Unified UWP build 46981207912](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/runs/46981207912).
It includes the GitHub connector UI, automatic file operations, reasoning budget
and Whisper fallback.

### Current bottleneck: memory and context

The 5 GB UWP budget constrains model weights, context/KV cache, runtime buffers
and the rest of the application. The LFM2.5 8B-A1B catalogue defaults to a
2,048-token context. A code-edit workflow needs room for the original code,
instructions, reasoning (if enabled) and the generated replacement files.

The current error does not prove memory exhaustion: a truncated generation
or invalid structured output can produce the same result. Capture the actual
context, prompt/completion tokens, finish reason, and memory measurements
before attributing the failure to RAM.

Related upstream evidence (not xAI Studio Series X measurements): the xllama
catalogue records a 2026-11-27 LFM2.5 8B-A1B context sweep on Series S:

| Context | Recorded peak (MB, as reported upstream) |
| ---: | ---: |
| 2,048 | 3,508 |
| 4,096 | 3,593 |
| 8,192 | 3,647 |

The reported increase from 2,048 to 8,192 is 139 MB. Upstream retained the
2,048 default for its own product memory gate. See the
[model manifest](uwp/models/manifest.json) and
[upstream benchmark directory](bench/results/2026-11-27-lfm25-8b-nctx/).

### Next experiments

| Priority | Experiment | Success criterion |
| --- | --- | --- |
| 1 | Verify actual UWP Game memory budget and current/peak memory | Record application limit, working set and available GPU budget where exposed |
| 2 | Test 4,096 and 8,192 context on the same GGUF | Successful load, valid generation, no allocation failure |
| 3 | Test 16,384 context only if prior tests leave headroom | Measured safe allocation and stable output |
| 4 | Add context and generation diagnostics | Report prompt, completion, reasoning, finish reason and structured-output failures |
| 5 | Reduce memory overhead | Compare unloading idle models and KV-cache configurations |
| 6 | Repeat GitHub create/read/improve/write | Valid second commit, preserved unrelated files, repeatable results |
| 7 | Explore native Xbox GDK development | Establish eligibility and actual usable memory limits |

Longer-term objective: investigate whether a supported native Xbox development
route offers a larger memory budget than UWP. Do not assume that the full
16 GB can be assigned to an application; access to GDK and console memory
entitlements must be established separately. No memory-limit bypass or native
port has been implemented.

### Test record template

For each new experiment, record the date, console, build/commit, model and
quantization, backend, context length, reasoning budget, prompt and generated
token counts, finish reason, load time, generation rate, memory limit and
peak memory (where available), result, and reproducible error.

Keep this log updated with failed as well as successful experiments.

## 2026-12-03 — Developer Lab discovery plan (not yet run)

The first build contains 11 configurations, including controls previously tested
by xllama. The next campaign intentionally reduces the scope to three model
variants for which no corresponding console benchmark was found in the
upstream matrix and benchmark directory. Absence of a record is not proof
that nobody has tested these models.

| Exact Hugging Face GGUF | Approximate file size | Purpose |
| --- | ---: | --- |
| [Ministral 3 3B Instruct Q4_K_M](https://huggingface.co/unsloth/Ministral-3-3B-Instruct-2512-GGUF) | 2.15 GB | Compact instruction model; exploratory CPU/GPU comparison |
| [Qwen3.5 4B Q4_K_M](https://huggingface.co/unsloth/Qwen3.5-4B-GGUF) | 2.74 GB | Hybrid model, text generation and context capacity |
| [Gemma 4 E4B IT Q3_K_S](https://huggingface.co/unsloth/gemma-4-E4B-it-GGUF) | 3.86 GB | Heavier model near the current memory budget |

The exact filenames and approximate sizes were checked against public model
repositories; runtime downloads still require SHA-256, revision and size
validation. The maximum is 21 CPU context trials plus one exploratory GPU
trial. Failures reduce this number. Tests verify short generation at an
allocated context; they do not prove full-context quality or image/audio
support. Legacy campaigns can resume unchanged, and the previous journal
can be exported from the new campaign. No new console measurements yet.

## 2026-12-03 — Expanded 20-model campaign (supersedes the three-model plan)

Execution order is fixed: three initial candidates, seven large discovery
candidates, then ten references from the upstream Series S model matrix.
The large candidates have no matching console result identified in that
matrix; this does not establish a world first. Qwen2.5-Coder-7B was previously
deferred by upstream, not documented as a measured Series S result. The
12B candidates use aggressive IQ2 quantization and are memory-boundary
experiments, not claims of higher quality or compatibility.

| Order | Exact GGUF file | Group | File GB (decimal, approx.) |
| ---: | --- | --- | ---: |
| 1 | [Ministral-3-3B-Instruct-2512-Q4_K_M.gguf](https://huggingface.co/unsloth/Ministral-3-3B-Instruct-2512-GGUF/tree/main) | Initial candidate | 2.15 |
| 2 | [Qwen3.5-4B-Q4_K_M.gguf](https://huggingface.co/unsloth/Qwen3.5-4B-GGUF/tree/main) | Initial candidate | 2.74 |
| 3 | [gemma-4-E4B-it-Q3_K_S.gguf](https://huggingface.co/unsloth/gemma-4-E4B-it-GGUF/tree/main) | Initial candidate | 3.86 |
| 4 | [Ministral-3-8B-Instruct-2512-Q3_K_M.gguf](https://huggingface.co/unsloth/Ministral-3-8B-Instruct-2512-GGUF/tree/main) | Large candidate | 4.24 |
| 5 | [Qwen3-8B-Q3_K_M.gguf](https://huggingface.co/unsloth/Qwen3-8B-GGUF/tree/main) | Large candidate | 4.12 |
| 6 | [Qwen2.5-Coder-7B-Instruct-Q3_K_M.gguf](https://huggingface.co/unsloth/Qwen2.5-Coder-7B-Instruct-GGUF/tree/main) | Large candidate | 3.81 |
| 7 | [DeepSeek-R1-0528-Qwen3-8B-Q3_K_M.gguf](https://huggingface.co/unsloth/DeepSeek-R1-0528-Qwen3-8B-GGUF/tree/main) | Large candidate | 4.12 |
| 8 | [Meta-Llama-3.1-8B-Instruct-Q3_K_M.gguf](https://huggingface.co/bartowski/Meta-Llama-3.1-8B-Instruct-GGUF/tree/main) | Large candidate | 4.02 |
| 9 | [Mistral-Nemo-Instruct-2407-IQ2_M.gguf](https://huggingface.co/bartowski/Mistral-Nemo-Instruct-2407-GGUF/tree/main) | Large candidate | 4.44 |
| 10 | [google_gemma-3-12b-it-IQ2_M.gguf](https://huggingface.co/bartowski/google_gemma-3-12b-it-GGUF/tree/main) | Large candidate | 4.31 |
| 11 | [LFM2.5-8B-A1B-UD-IQ3_S.gguf](https://huggingface.co/unsloth/LFM2.5-8B-A1B-GGUF/tree/main) | Series S reference | 3.57 |
| 12 | [granite-4.0-h-tiny-Q3_K_S.gguf](https://huggingface.co/ibm-granite/granite-4.0-h-tiny-GGUF/tree/main) | Series S reference | 3.06 |
| 13 | [Phi-4-mini-instruct-Q4_K_M.gguf](https://huggingface.co/unsloth/Phi-4-mini-instruct-GGUF/tree/main) | Series S reference | 2.49 |
| 14 | [gemma-4-E2B-it-Q3_K_S.gguf](https://huggingface.co/unsloth/gemma-4-E2B-it-GGUF/tree/main) | Series S reference | 2.45 |
| 15 | [LFM2-2.6B-Q4_K_M.gguf](https://huggingface.co/LiquidAI/LFM2-2.6B-GGUF/tree/main) | Series S reference | 1.56 |
| 16 | [Llama-3.2-3B-Instruct-Q3_K_S.gguf](https://huggingface.co/unsloth/Llama-3.2-3B-Instruct-GGUF/tree/main) | Series S reference | 1.54 |
| 17 | [Qwen3-1.7B-Q4_K_M.gguf](https://huggingface.co/unsloth/Qwen3-1.7B-GGUF/tree/main) | Series S reference | 1.11 |
| 18 | [Qwen2.5-Coder-1.5B-Instruct-Q4_K_M.gguf](https://huggingface.co/unsloth/Qwen2.5-Coder-1.5B-Instruct-GGUF/tree/main) | Series S reference | 0.99 |
| 19 | [LFM2.5-1.2B-Instruct-QAD-Q4_0.gguf](https://huggingface.co/LiquidAI/LFM2.5-1.2B-Instruct-GGUF/tree/main) | Series S reference | 0.70 |
| 20 | [LFM2.5-350M-QAD-Q4_0.gguf](https://huggingface.co/LiquidAI/LFM2.5-350M-GGUF/tree/main) | Series S reference | 0.22 |

Maximum 142 trials (140 CPU + 2 GPU). About 55.5 GB cumulative model files if none can be reused. Only one temporary model is retained at a time; the existing 4.6 GB file cap and memory admission remain in force. Reference SHA-256 values are copied from the upstream catalogue in the fork and validated against download metadata before reuse or download. A changed reference is rejected rather than silently substituted. The earlier journal formats remain resumable. These are short generation tests at successively allocated context sizes, not a fully occupied context stress test, and the prompt, batching and build can differ from upstream. Compare compatibility and trends first; exact performance replication requires matching the original protocol. No console measurements yet.
