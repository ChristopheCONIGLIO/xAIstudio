# Contributing to xAI studio

This project focuses on the Xbox-hosted AI workspace, its web UI and autonomous workflow execution.

Open an issue or pull request in [this repository](https://github.com/ChristopheCONIGLIO/xAIstudio) with a clear description, the affected version, and reproduction steps. For UI changes, include screenshots where useful. For console changes, indicate the Xbox model, package and what was actually tested.

- Preserve Xbox-side execution and persistence; do not move orchestration or inference into the browser.
- Keep the embedded UI lightweight, with no external web server dependency.
- Preserve the existing inference API and third-party licence notices.
- Use the existing Unified UWP build and verify changes on console before claiming compatibility.
- Engine patches and build infrastructure inherited from xllama have their own technical constraints; consult [upstream references](docs/upstream-reference.md).

Do not report upstream benchmark results as xAI studio measurements.
