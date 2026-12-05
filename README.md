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
| **Audio** | Local speech recognition and synthesis. |
| **Workflow** | Connect text, image, GitHub and WAV audio blocks, then run or repeat the graph. |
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

## GitHub and audio workflow prototype

The new workflow runner is served by the Xbox itself. From core 117 remote, use **Open Xbox workflows** to access it. It is not the legacy browser-only workflow engine.

1. Create a dedicated, disposable test repository with an existing `main` branch (initialise with a README). Generate a fine-grained PAT restricted to that repository, with Contents read/write.
2. On the console-hosted interface, use the **Connectors** header shortcut or Settings → Connectors. Enter `owner/repository` and the PAT, then click Connect GitHub. The Xbox checks repository access and reads the main branch; a private repository is supported. A successful connection confirms read access, not write access. Run Hello World to verify writes. The token is retained in process memory until disconnect or app restart. Use a trusted private network; the console interface uses HTTP and is not authenticated.
3. Click **Add 2 GitHub test workflows**. The templates do not run automatically.
4. Run **GitHub 1 — Hello World** (once). It writes `core117-hello.html` without removing other files.
5. Run **GitHub 2 — Create and improve**. Choose a working local model with enough context. The first AI block creates a compact game, GitHub commits the files, reads the project back, the second AI block revises it, and GitHub commits the changes. Inspect Runs for the commit SHA, changed and deleted paths, and errors.

GitHub nodes have two actions: **Read project** and **Write files**. File selection, paths, response formatting and commit messages are automatic. A new node selects the connected repository; a previously configured node remains pinned to its repository. Reconfigure older manual, list or reset nodes by selecting a supported action. Reset is no longer available.

The preceding Conversation automatically requests a JSON file bundle (up to 8 file operations). A complete standalone HTML answer is also accepted as index.html. Write files applies additions, complete replacements and explicit deletions in one Git tree/commit based on the current main tree, leaving unrelated files intact. Deletion is allowed only for a file included in the current read snapshot; stale snapshots and overwrites of omitted files are rejected. No deletion is inferred from missing files. Read project selects complete source files based on the next model prompt and estimated context budget (up to 12 files, 12 KB input), and reports omissions; large projects may require a larger context. The reader skips hidden files and common credential/dependency paths.

HTML output is checked for a complete document, and surrounding text or a single fenced block is removed. JSON is parsed; JS/Python require a single fenced block (not a language syntax check). Structured output is attempted up to three times when invalid; downstream blocks do not execute after failure. This does not guarantee working generated code. No force pushes are used.

For audio, connect Trigger → Audio input → Speech to text → Conversation → Text to speech. WAV uploads and generated WAV workflow assets are limited to 3 MiB; Whisper transcription is limited to 30 seconds. Audio can be played/downloaded from Runs. The workspace has a shared 24 MiB quota; repeated audio runs may fill it. These new workflow features require a new Unified package and console verification.

## Reasoning and speech recognition

Conversation settings and workflow text nodes expose a reasoning token budget on supported GGUF models (-1 = unlimited/default; 0 = close the thinking block as soon as possible). The budget is inside the reply token limit and may be reduced to fit. Whisper transcription now retries poor or repetitive decodes within its time budget, based on upstream xllama #1094. These ports require fresh Xbox validation.

## Developer Lab

Open **Settings → General → Developer Lab** to launch the separate Xbox-hosted
benchmark page. It runs one GGUF at a time, checks memory before allocation,
tries context sizes up to 32,768 and records short-generation metrics. CPU is
tested first; GPU comparison is restricted to designated candidates.
New campaigns use the ordered 20-model Discovery and Series S reference
suite: the three initial candidates, seven large 7–12B candidates, and ten
previously measured Series S reference GGUFs. Reference files must match the
upstream manifest SHA-256. CPU is tested first, with two designated GPU
comparisons. Existing 11-model and three-model journals remain readable and
resumable using their original plans. See [the experiment log](EXPERIMENTS.md)
for exact variants and the limits of comparing the two consoles. Starting a new campaign archives the immediately
previous campaign as an exportable JSON file. The UI refreshes every two
seconds, showing the active context, backend, trial count, live memory,
download progress, recent checkpoint activity and max context reached.
All multimodal-capable candidates are tested as text-only GGUF sessions. The lab does not alter the regular model catalogue and cleans
only its own temporary downloads. It checkpoints every trial and skips the
interrupted model when Core 117 restarts. Stop is cooperative; a current
network download may need to finish. JSON, CSV and Markdown exports are
available on the separate page. Full-context stability and console behaviour
remain to be validated. No claim is made that a short generation fills the
allocated context or that GPU offload raises the UWP memory limit.

## Project status

Early Developer Mode project. The first embedded web studio has been exercised on Xbox Series X; the latest interface revisions remain subject to a fresh console build and test. Models run one task at a time; speed and compatibility depend on the selected model and console resources.

## Credits & licence

core 117 is developed and maintained by [ChristopheCONIGLIO](https://github.com/ChristopheCONIGLIO).

**Powered by [xllama](https://github.com/gianlucamazza/xllama)**, the open-source Xbox inference engine created by Gianluca Mazza and its contributors. core 117 builds on that substantial work and adds a console-hosted AI workspace, an autonomous workflow runner and persistent browser-accessible histories.

The original MIT copyright notice and third-party notices are retained. See [LICENSE](LICENSE), [NOTICE](NOTICE), [model and runtime licences](LICENSES/) and [contributors](CONTRIBUTORS.md).

Independent project; not affiliated with or endorsed by Microsoft or Xbox.

[Experiment log](EXPERIMENTS.md) · [Documentation](docs/README.md) · [Roadmap](ROADMAP.md) · [Changelog](CHANGELOG.md) · [Security](SECURITY.md)
