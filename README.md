<div align="center">

<img src="uwp/studio/favicon.svg" alt="" width="90">

# xAI Studio

**Your AI. Your Xbox.**

Turn your Xbox into a local AI server. Control everything from your browser.

[Download](https://github.com/ChristopheCONIGLIO/xAIstudio/releases) · [Install](#installation) · [Features](#features) · [How it works](#how-it-works) · [User guide](docs/using-the-app.md)

<img src="docs/screenshots/09-xbox-setup.webp" alt="xAI Studio running on an Xbox Series X" width="720">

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

## xAI Studio in action

<table>
<tr>
<td width="50%"><b>Local chat</b><br><a href="docs/screenshots/02-chat-answer.webp"><img src="docs/screenshots/02-chat-answer.webp" alt="Qwen3.5 answering a question about black holes" width="100%"></a></td>
<td width="50%"><b>Image generation</b><br><a href="docs/screenshots/04-image-generation.webp"><img src="docs/screenshots/04-image-generation.webp" alt="Xbox controller generated with SD-Turbo" width="100%"></a></td>
</tr>
<tr>
<td width="50%"><b>Visual workflows</b><br><a href="docs/screenshots/05-workflow-editor.webp"><img src="docs/screenshots/05-workflow-editor.webp" alt="Visual workflow editor with AI and GitHub nodes" width="100%"></a></td>
<td width="50%"><b>Workflow results</b><br><a href="docs/screenshots/07-workflow-result.webp"><img src="docs/screenshots/07-workflow-result.webp" alt="Completed image workflow" width="100%"></a></td>
</tr>
</table>

See the [illustrated user guide](docs/using-the-app.md) for all screenshots, including thinking controls, code generation, live workflow execution and the model library.

## Installation

**Requirements:** Xbox in Developer Mode, a device on the same trusted local network, and enough storage for the models.

1. Enable [Xbox Developer Mode](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation).
2. Download `xAI-Studio-Xbox.zip` from [Releases](https://github.com/ChristopheCONIGLIO/xAIstudio/releases). Development builds remain available from [Actions](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml).
3. Enable Xbox Device Portal in Dev Home and install the MSIX with the supplied dependency and signing certificate as required.
4. **Required: set UWP Type to Game** in Dev Home: highlight xAI Studio, open View details with the controller's View button, and change App to Game. App mode does not provide enough memory for the starter models.
5. Launch xAI Studio and allow initial model setup to complete.
6. Open the address displayed on the television in your browser, for example `http://192.168.1.21:11434`.

[Detailed installation guide](docs/install-release.md) · [User guide](docs/using-the-app.md)

Physical Xbox Series X screenshots supplied on 7 December 2026 show the browser interface, Qwen3.5 GPU chat, image generation, workflow execution and the installed model library. These screenshots are partial validation evidence, not a complete release acceptance test. Series S compatibility has not been independently established for this fork. See the [console validation checklist](docs/release-readiness.md).

> The local HTTP server does not authenticate clients. Only use it on a trusted private network. Never expose the port to the internet.

## Contact & feedback

Questions, suggestions or bug reports? Contact [christophe.coniglio@gmail.com](mailto:christophe.coniglio@gmail.com) or open a [GitHub issue](https://github.com/ChristopheCONIGLIO/xAIstudio/issues). For suspected security vulnerabilities, please use email rather than posting details publicly.

## Credits & license

xAI Studio is maintained by [ChristopheCONIGLIO](https://github.com/ChristopheCONIGLIO), powered by the [xllama](https://github.com/gianlucamazza/xllama) inference engine created by Gianluca Mazza and its contributors. Original copyright and third-party notices are retained.

[MIT license](LICENSE) · [Third-party notices](LICENSES/NOTICE) · [Privacy](docs/privacy.md) · [Security](docs/SECURITY.md)

Independent project. Not affiliated with or endorsed by Microsoft, Xbox, or xAI.