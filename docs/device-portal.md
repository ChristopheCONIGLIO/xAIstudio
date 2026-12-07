# Xbox Device Portal

Xbox Device Portal is Microsoft's management interface for a console in Developer Mode. It is separate from the xAI Studio browser workspace.

1. Activate [Xbox Developer Mode](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/devkit-activation).
2. In Dev Home, open Remote Access settings, enable Device Portal and set authentication credentials.
3. On a device on the same trusted network, open the HTTPS address displayed in Dev Home (normally port 11443).
4. In My games & apps, install the xAI Studio MSIX, required framework dependency and matching signing certificate.
5. Launch xAI Studio and open its displayed HTTP address in your browser (normally port 11434).

For an update, install the newer package revision over the existing installation. Uninstalling can erase models, chats and workflows.

The Device Portal login does not secure xAI Studio's own HTTP server. Do not publish either port to the internet.

For screenshots and platform-specific instructions see [Microsoft's Device Portal documentation](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/device-portal-xbox). See also [xAI Studio installation](install-release.md).
