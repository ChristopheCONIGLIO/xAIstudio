# Install xAI studio on Xbox

## Requirements

- Xbox Series console in Developer Mode (Series X tested with the first embedded studio).
- Xbox developer account and access to Dev Home.
- A computer or phone on the same trusted local network.
- Internet access and sufficient console storage for the initial models.

## 1. Prepare Developer Mode

Activate Microsoft's [Xbox Developer Mode](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation). In Dev Home, enable Xbox Device Portal in Remote Access settings, configure authentication, and open the HTTPS address displayed on the console, normally `https://<xbox-ip>:11443`.

The Device Portal uses its own credentials and certificate. It is separate from the xAI studio web server.

## 2. Get the package

Use only this repository's [Releases](https://github.com/ChristopheCONIGLIO/xAIstudio/releases) or its [UWP build artifacts](https://github.com/ChristopheCONIGLIO/xAIstudio/actions/workflows/build-uwp.yml). If using CI, choose the successful **Unified** build for the desired commit. The archive and internal package names may still contain `xllama`; the installed application is xAI studio.

Extract the archive. Locate the MSIX, `Microsoft.VCLibs.x64.14.00.appx`, test signing certificate and `SHA256SUMS` if supplied. Keep every file named in the checksums together.

Verify the supplied checksums:

```bash
# macOS
shasum -a 256 -c SHA256SUMS
# Linux
sha256sum -c SHA256SUMS
```

All entries must report OK. Do not install an unverified or unexpected package.

## 3. Install

In Xbox Device Portal, open My games & apps, add the MSIX and supply the Visual C++ framework dependency when prompted. Supply the matching test certificate if required. If the certificate is rejected, use the platform's supported test-signing procedure; do not disable security checks.

The original [Device Portal documentation](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/device-portal-xbox) explains the console's installation UI.

## 4. Start xAI studio

Launch xAI studio from Dev Home. On first launch it prepares the default text and image models. Downloads require internet access; the local inference does not require a cloud AI account.

When the console is ready, open the HTTP address shown on its screen, normally `http://<xbox-ip>:11434`.

Leave xAI studio active on Xbox while using it. You may close the web browser during an autonomous workflow and reconnect later.

## Troubleshooting

- Cannot connect: verify the address and port, the console app is active, and both devices are on the same trusted LAN.
- Package refused: verify the MSIX, framework dependency and matching signing certificate.
- Initial model download fails: check internet access and free storage; use Retry on the Xbox.
- Model fails to load: try a smaller compatible model or inspect console logs and model settings.

The default HTTP service has no authentication. Do not forward the port to the internet.

[Using xAI studio](using-the-app.md)
