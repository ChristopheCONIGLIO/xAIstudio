# core 117

<img src="uwp/studio/favicon.svg" alt="core 117 logo" width="96">

**An open-source autonomous AI platform for Xbox.**

Turn your Xbox into a local AI server. Chat with language models, generate images, and build visual AI workflows from any browser on your home network.

No external inference service is required. The console hosts the interface, runs the models, executes workflows and stores the results. The browser is only the control surface.

## What you can do

| Workspace | Purpose |
| --- | --- |
| **Conversation** | Chat with installed language models, stream responses and manage your history. |
| **Image** | Generate images locally with SD-Turbo, with optional quality and seed settings. |
| **Workflow** | Connect text and image generation blocks on a visual canvas, then run or repeat the graph. |
| **Runs** | Inspect workflow calls, outputs and execution details. |

Import compatible models directly from the web settings. Conversations, images, workflows and execution results are saved on the Xbox. A running workflow does not require the browser to remain open; the Xbox app must stay active.

## Install on Xbox

Requires an Xbox Series console in **Developer Mode**, a computer or phone on the same local network, and internet access for the initial model downloads. Development has been tested on Xbox Series X; this fork has not been independently validated on Series S.

1. Activate [Xbox Developer Mode](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation).
2. Get the core 117 package from this repository's [Releases](https://github.com/ChristopheCONIGLIO/xAIstudio/releases), when available, or a successful [UWP build](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml). Select the **Unified** package.
3. In Xbox Dev Home, enable Xbox Device Portal and open its HTTPS address in your browser.
4. Extract the build archive and install the MSIX with the supplied Visual C++ dependency and test certificate as required. Verify the supplied SHA-256 checksums before installing.
5. Launch **core 117** on the console. On first launch, wait for the required text and image models to finish downloading.
6. Open the HTTP address shown on the Xbox, normally `http://<xbox-ip>:11434`, on a device connected to the same network.

[Installation guide](docs/install-release.md) · [Using core 117](docs/using-the-app.md)

**Security:** the local API starts automatically and does not require authentication. Use only a trusted LAN; do not expose the port to the internet.

## Project status

Early Developer Mode project. The first embedded web studio has been exercised on Xbox Series X; the latest interface revisions remain subject to a fresh console build and test. Models run one task at a time; speed and compatibility depend on the selected model and console resources.

## Credits & licence

core 117 is developed and maintained by [ChristopheCONIGLIO](https://github.com/ChristopheCONIGLIO).

**Powered by [xllama](https://github.com/gianlucamazza/xllama)**, the open-source Xbox inference engine created by Gianluca Mazza and its contributors. core 117 builds on that substantial work and adds a console-hosted AI workspace, an autonomous workflow runner and persistent browser-accessible histories.

The original MIT copyright notice and third-party notices are retained. See [LICENSE](LICENSE), [NOTICE](NOTICE), [model and runtime licences](LICENSES/) and [contributors](CONTRIBUTORS.md).

Independent project; not affiliated with or endorsed by Microsoft or Xbox.

[Documentation](docs/README.md) · [Roadmap](ROADMAP.md) · [Changelog](CHANGELOG.md) · [Security](SECURITY.md)
