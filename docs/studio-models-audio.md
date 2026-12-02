# Studio models and audio
- Catalogue Xbox lists bundled and locally imported models, including the supported SD-Turbo image model.
- Hugging Face discovery runs on the console. Search public text-generation GGUF repositories (50 results per search), then open the selected repository's single-file GGUF variants. No arbitrary URL, gated repository, split GGUF or projector download.
- Imported files are pinned to an immutable commit and SHA-256 returned by Hugging Face. The Xbox rechecks the selection and enforces a 4.6 GB decimal size limit. At 4.2 GB or above, user confirmation is required and the initial context is 512. The existing session memory admission still applies.
- Imports use the existing downloader and a separate LocalState/studio-models.json manifest. The model stays installed on disk; loading is on demand. No model is downloaded in the browser.
- Audio: fixed Whisper base for WAV-to-text (30 seconds, language explicit); first use downloads the bundled pinned model if needed. Text-to-speech uses an installed console voice via WinRT, not an external TTS model. Xbox voice availability has not been validated. Results are saved on console. Audio is not yet a workflow node or a downloadable catalogue category.
- Other image architectures and image-to-text are not enabled. The current pipeline supports SD-Turbo ONNX only.
- Upstream backports: ASR timeout ba82c44c, LFM 8B default context 2048 from 987c4fb7. The upstream MIT notices are preserved.
- Security: custom imports Developer Mode only; do not expose this unauthenticated LAN server outside a trusted local network. Model files from third parties have their own licensing and trust properties. Integrity checks do not prove safety or compatibility.
- Validation pending: C++/UWP compile, live API, downloading, audio and reconnect on Xbox. Browser JS syntax checked only.
