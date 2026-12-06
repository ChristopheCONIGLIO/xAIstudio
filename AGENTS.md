# xAI Studio development guide

- Product: Xbox-hosted local AI server and browser workspace. See README.md.
- Embedded interface: uwp/studio/index.html. Native Xbox screen: uwp/MainPage.cpp. Server: uwp/api-server.cpp and uwp/studio-server.inc.
- Build: .github/workflows/build-uwp.yml, Unified Developer Mode package only.
- Keep orchestration, inference and persistent data on the console.
- Preserve engine compatibility, model pins and original license notices.
- Never claim compilation or console validation without evidence.
- Upstream technical history: https://github.com/gianlucamazza/xllama.
