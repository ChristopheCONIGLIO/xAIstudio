# Install xAI Studio on Xbox

## Requirements

- Xbox Series console in Developer Mode (Series X partially validated; Series S not independently validated).
- Xbox developer account and access to Dev Home.
- xAI Studio must be classified as **Game** (UWP Type) before running the starter models.
- A computer or phone on the same trusted local network.
- Internet access and about 5.65 GB of starter-model download storage, plus temporary working space.

## 1. Prepare Developer Mode

Activate Microsoft's [Xbox Developer Mode](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation). In Dev Home, enable Xbox Device Portal in Remote Access settings, configure authentication, and open the HTTPS address displayed on the console, normally `https://<xbox-ip>:11443`.

The Device Portal uses its own credentials and certificate. It is separate from the xAI Studio web server.

## 2. Get the package

**[Download v1.0.0 — xAI-Studio-Xbox.zip (26.5 MB)](https://github.com/ChristopheCONIGLIO/xAIstudio/releases/download/v1.0.0/xAI-Studio-Xbox.zip)** · [SHA-256 checksum](https://github.com/ChristopheCONIGLIO/xAIstudio/releases/download/v1.0.0/xAI-Studio-Xbox.zip.sha256) · [Release notes](https://github.com/ChristopheCONIGLIO/xAIstudio/releases/tag/v1.0.0)

Use only this repository's [Releases](https://github.com/ChristopheCONIGLIO/xAIstudio/releases) or its [UWP build artifacts](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml). If using CI, choose the successful **Unified** build for the desired commit. The current download is named `xAI-Studio-Xbox.zip`. Older build artifacts were named `xllama-appx`. Internal MSIX, executable and certificate filenames may retain `xllama`; the installed application is xAI Studio.

Extract the archive. Locate the MSIX, `Microsoft.VCLibs.x64.14.00.appx`, test signing certificate and `SHA256SUMS` if supplied. Keep every file named in the checksums together.

If a `SHA256SUMS` file is supplied, verify its checksums:

```bash
# macOS
shasum -a 256 -c SHA256SUMS
# Linux
sha256sum -c SHA256SUMS
```

On Windows, before extraction, compare the SHA-256 value from PowerShell's `Get-FileHash .\xAI-Studio-Xbox.zip -Algorithm SHA256` with the separately downloaded `xAI-Studio-Xbox.zip.sha256`. On macOS/Linux put both files together and run `shasum -a 256 -c xAI-Studio-Xbox.zip.sha256` or `sha256sum -c xAI-Studio-Xbox.zip.sha256`.

All entries must report OK. Do not install an unverified or unexpected package.

## 3. Install

For an existing xAI Studio installation, install the newer revision over it. Do not uninstall the existing application just to update: uninstalling can delete installed models and other LocalState data. The package identity must remain `ChristopheCONIGLIO.xAIstudio` with its matching publisher certificate.

In Xbox Device Portal, open My games & apps, add the MSIX and supply the Visual C++ framework dependency when prompted. Supply the matching test certificate if required. If the certificate is rejected, use the platform's supported test-signing procedure; do not disable security checks.

The original [Device Portal documentation](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/device-portal-xbox) explains the console's installation UI.

## 4. Set UWP Type to Game (required)

Before launching xAI Studio, configure its resource classification in Developer Mode. The default **App** classification can prevent the starter AI models from loading because of its lower memory allowance.

1. In Dev Home, locate xAI Studio under Games and apps.
2. Highlight xAI Studio and press the controller's **View** button (two overlapping squares).
3. Select **View details**.
4. Under **UWP Type** (also called App type), change **App** to **Game** and confirm.
5. Return to Dev Home and launch xAI Studio. If it was already running, close and relaunch it. Check this setting again after reinstalling or updating.

This is the resource classification of the installed UWP package, not the console's Retail Mode or the television's Game Mode. See [DirectX and UWP on Xbox](https://walbourn.github.io/directx-and-uwp-on-xbox-one/) for the Dev Home setting.

## 5. Start xAI Studio

Launch xAI Studio from Dev Home. On first launch it prepares Qwen3.5 4B Q4_K_M (GPU, 32,768-token starting context), SD-Turbo and Whisper base. The three models use about 5.65 GB of download storage, plus temporary working space. The console downloads them one at a time automatically; system voices handle speech synthesis. The browser displays the setup status and can retry a failed setup. Downloads require internet access; the local inference does not require a cloud AI account.

When the console is ready, open the HTTP address shown on its screen, normally `http://<xbox-ip>:11434`.

Leave xAI Studio active on Xbox while using it. Workflows are designed to keep running when the browser is closed, but unattended execution has not yet been fully validated.

## Troubleshooting

- Cannot connect: verify the address and port, the console app is active, and both devices are on the same trusted LAN.
- Package refused: verify the MSIX, framework dependency and matching signing certificate.
- Initial model download fails: check internet access and free storage; use Retry on the Xbox.
- Model fails to load: first verify UWP Type is **Game** in Dev Home, then try a smaller compatible model or inspect console logs and model settings.

The default HTTP service has no authentication. Do not forward the port to the internet.

[Using xAI Studio](using-the-app.md)
