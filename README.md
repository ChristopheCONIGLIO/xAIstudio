# xAI Studio

**Your AI. Your Xbox.**

Turn your Xbox into an autonomous local AI server. Launch xAI Studio on the console, open its address on your computer, and control your AI from your browser. The Xbox hosts the interface, runs the models and saves your work. No separate PC server or cloud AI subscription is required.

## What you can do

| Workspace | Features |
| --- | --- |
| Chat | Talk to local language models, stream replies, keep conversations and copy formatted code. |
| Image | Generate images locally with compatible models. |
| Audio | Transcribe WAV audio and generate speech. |
| Automate | Build visual workflows, execute them on the console and inspect their results in Runs. |

The model library includes Installed, Verified and Explore (Hugging Face). Model compatibility, memory usage and speed depend on the console and model.

## How it works

```mermaid
flowchart LR
    PC["PC / phone browser"] <-->|"Local network"| X["Xbox — xAI Studio server"]
    X --> M["Local inference engine"]
    X --> W["Autonomous workflows"]
    X --> S["Models, history and results"]
```

The browser is a control surface, not the execution engine. Once a workflow starts, you can close the browser and reconnect later. Keep the Xbox application running. Jobs execute sequentially; closing or suspending the console application can interrupt them.

## Install

1. Enable [Xbox Developer Mode](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation).
2. Download a compatible **Unified** package from [Releases](https://github.com/ChristopheCONIGLIO/xAIstudio/releases) when available, or a successful [UWP build](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml).
3. Enable Xbox Device Portal in Dev Home and install the MSIX with the supplied dependency and signing certificate as required.
4. Launch xAI Studio. Allow initial model downloads to complete.
5. On a PC or phone on the same network, open the HTTP address shown on your Xbox, normally `http://<xbox-ip>:11434`.

[Full installation instructions](docs/install-release.md) · [Using xAI Studio](docs/using-the-app.md)

**Security:** the local server is not authenticated. Use a trusted private network only. Do not forward the port to the internet. Internet access is needed for model downloads and optional external connectors.

**Compatibility:** the initial embedded studio was tested on Xbox Series X. The latest revisions require a fresh build and console validation. Series S support has not been independently validated for this fork.

## Credits

xAI Studio is maintained by [ChristopheCONIGLIO](https://github.com/ChristopheCONIGLIO) and powered by [xllama](https://github.com/gianlucamazza/xllama), the open-source inference engine created by Gianluca Mazza and its contributors. The original MIT copyright and third-party notices are retained.

[MIT license](LICENSE) · [Third-party notices](NOTICE) · [Contributors](CONTRIBUTORS.md) · [Privacy](docs/privacy.md) · [Security](SECURITY.md)

Independent project; not affiliated with or endorsed by Microsoft or Xbox.
