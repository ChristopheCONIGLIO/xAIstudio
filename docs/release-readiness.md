# Xbox validation checklist

This is the release gate for the current xAI Studio Developer Mode package. It does not represent a Microsoft Store release or a claim of full Xbox compatibility.

## Evidence

- Build #63 (commit `a3ba18d`): GitHub Actions succeeded on 7 December 2026 (CET); the Unified package was generated. [Build](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/runs/47717130417).
- Subsequent builds: check the exact commit and package before testing.
- Build #69 (commit `dad329a`): GitHub Actions succeeded on 7 December 2026. [Build](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/runs/47916721133).
- Physical Xbox Series X observations supplied by the maintainer on 7 December 2026: console screen with browser address, browser workspace, Qwen3.5 4B GPU chat with Off and Limited selected, code generation, SD-Turbo image output, workflow editor and simulation, completed image workflow (10.0 s), installed model library containing the three starter models.
- [View the original interface and hardware screenshots in the illustrated user guide](using-the-app.md).
- Version 1.0.0 (build #70, commit `5a7940d`): successful build and public release. The maintainer reports a successful test on Xbox Series X on 7 December 2026. [Release](https://github.com/ChristopheCONIGLIO/xAIstudio/releases/tag/v1.0.0). Individual acceptance checks for this package remain to be documented.
- Physical Xbox testing: **partial evidence recorded**. Remaining acceptance checks, including audio, restart, autonomous execution with browser closed and Series S, are not established by these screenshots.
- Series S: **not independently validated** for this fork.

## Record before testing

Record the build/run ID, commit, installed MSIX version, console model, app designation, test date and models used. Use a trusted LAN. Preserve existing LocalState and model downloads; do not uninstall merely to update.

## Acceptance checks

| Test | Expected result | Status |
| --- | --- | --- |
| Package download | Correct archive name; MSIX, required dependency and certificate are present | Pending |
| Fresh install (separate test environment only) | Signed package installs and launches | Pending |
| In-place update | Existing models, chats and workflows are retained | Pending |
| UWP classification | Set UWP Type to Game in Dev Home before launching; verify again after updates | Required; verify on each installation |
| TV screen | Black background, consistent icon/splash, URL shown, no clipped text | Pending |
| Browser | Workspace loads on desktop and phone; reconnect after closing tab | Pending |
| First launch | Qwen3.5 4B, SD-Turbo and Whisper download automatically; browser shows progress and opens when ready | Pending |
| Setup recovery | Interrupt connection, reconnect browser, retry failed setup; retain verified files | Pending |
| Manual recovery | Interrupt manual import, retry registered model; confirm only fully installed models are offered | Pending |
| Model library | List installed models; search, download and delete a disposable test model | Pending |
| Chat CPU | Known compatible model returns a valid streamed answer | Pending |
| Chat GPU | Supported model responds or clearly reports unsupported GPU | Pending |
| Chat history | Create, rename, pin, reopen and delete a disposable session | Pending |
| Image | Generate and display an image with a compatible installed model | Pending |
| Audio | Transcribe a short WAV and generate speech with compatible models | Pending |
| Workflow | Execute a small multi-step workflow; inspect outputs and logs | Pending |
| Autonomous run | Close browser during a workflow; reconnect and inspect result | Pending |
| GitHub connector | With an authorized disposable test repo, exercise read/write and disconnect | Pending |
| Error handling | Cancel a job; try an unavailable model; confirm clear errors and recovery | Pending |
| Restart | Restart the Xbox app; data persists; interrupted jobs are not marked successful | Pending |
| Network isolation | Confirm trusted LAN only; no internet port forwarding | Pending |

Mark each check PASS, FAIL, BLOCKED or NOT APPLICABLE and attach evidence. Do not label a package console-validated while required checks remain pending. A separate Xbox Series S run is necessary before claiming verified Series S support.

[Installation](install-release.md) · [Security](SECURITY.md) · [Build workflow](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml)
