# xAI Studio development guide

xAI Studio is a console-hosted AI workspace built on the xllama engine. Read [README.md](README.md) for product scope and [docs/xai-studio-web-port.md](docs/xai-studio-web-port.md) for architecture.

- The Xbox is the source of truth for jobs, models and saved data; the browser renders and sends commands only.
- Embedded UI: `uwp/studio/index.html`. Native console UI: `uwp/MainPage.cpp`. Server: `uwp/api-server.cpp` and `uwp/studio-server.inc`.
- Use the Unified UWP package for Xbox validation. Keep the engine and existing APIs compatible.
- Never claim compilation or console validation without evidence. Batch changes on a working branch; do not start a build until requested.
- Keep MIT copyright and all runtime/model licence notices.
- For inherited engine conventions, build commands, AppContainer constraints and safety gates, consult the [original engineering guide](https://github.com/ChristopheCONIGLIO/xAIstudio/blob/cbf9332c517ad20eb19b44b63e457f0e78385a00/AGENTS.md) and [upstream reference index](docs/upstream-reference.md).

Do not treat the inherited upstream research roadmap, release metadata or benchmark results as xAI Studio deliverables.
