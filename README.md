<div align="center">

<img src="uwp/studio/favicon.svg" alt="" width="90">

# xAI Studio

**Your AI. Your Xbox.**

Turn your Xbox into a local AI server. Control everything from your browser.

[Install](#installation) · [Features](#features) · [How it works](#how-it-works) · [User guide](docs/using-the-app.md)

</div>

---

## How it works

Start xAI Studio on your Xbox. Open its local address from your PC, Mac or phone. The console runs the AI, hosts the interface and stores your work. Your browser is simply the control panel.

```mermaid
flowchart LR
    B["PC / Mac / Phone"] <-->|"Local network"| X["Xbox · xAI Studio"]
    X --> M["Local AI models"]
    X --> W["Autonomous workflows"]
    X --> D["Local storage"]
```

**No PC-side server. No cloud AI subscription.** Workflows continue on the console when you close your browser, as long as the Xbox application stays active. Internet access is needed for model downloads and optional online connectors.

## Features

| | Workspace | What you can do |
| :---: | --- | --- |
| 💬 | **Chat** | Chat with local language models, keep history, copy syntax-highlighted code and choose Off, Limited or Auto thinking on supported models. |
| 🖼️ | **Image** | Generate images locally and inspect them in an interactive zoomable viewer. |
| 🔊 | **Audio** | Transcribe WAV audio and generate speech. |
| ⚡ | **Automate** | Connect AI blocks, run visual workflows autonomously and inspect results with unread indicators and interactive image previews. |

Manage language models in Installed, Verified and Explore. Browse Hugging Face, install compatible models and run short inference checks. Model speed and context depend on available console memory. Jobs run sequentially.

## Installation

**Requirements:** Xbox in Developer Mode, a device on the same trusted local network, and enough storage for the models.

1. Enable [Xbox Developer Mode](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation).
2. Download `xAI-Studio-Xbox.zip` from a successful [Xbox build](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml) (sign in to GitHub to download build artifacts).
3. Enable Xbox Device Portal in Dev Home and install the MSIX with the supplied dependency and signing certificate as required.
4. Launch xAI Studio and allow initial model setup to complete.
5. Open the address displayed on the television in your browser, for example `http://192.168.1.21:11434`.

[Detailed installation guide](docs/install-release.md) · [User guide](docs/using-the-app.md)

Physical Xbox Series X screenshots supplied on 7 December 2026 show the browser interface, Qwen3.5 GPU chat with Thinking Off and Limited, SD-Turbo image generation, workflow execution and the installed model library. These observations are partial validation evidence, not a complete release acceptance test. Series S compatibility has not been independently established for this fork. See the [console validation checklist](docs/release-readiness.md).

> The local HTTP server does not authenticate clients. Only use it on a trusted private network. Never expose the port to the internet.

## Credits & license

xAI Studio is maintained by [ChristopheCONIGLIO](https://github.com/ChristopheCONIGLIO), powered by the [xllama](https://github.com/gianlucamazza/xllama) inference engine created by Gianluca Mazza and its contributors. Original copyright and third-party notices are retained.

[MIT license](LICENSE) · [Third-party notices](LICENSES/NOTICE) · [Privacy](docs/privacy.md) · [Security](docs/SECURITY.md)

Independent project. Not affiliated with or endorsed by Microsoft or Xbox.
