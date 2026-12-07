# xAI Studio architecture

xAI Studio is an Xbox UWP application that embeds a browser workspace and a local inference server. The inference engine is derived from [xllama](https://github.com/gianlucamazza/xllama) by Gianluca Mazza and contributors.

```mermaid
flowchart LR
  Browser["Browser on PC / Mac / phone"] <-->|"Trusted LAN / HTTP"| Server["Xbox UWP server"]
  Server --> Studio["Studio commands and job scheduler"]
  Studio --> Engine["Inference engine"]
  Studio --> State["Xbox LocalState"]
  Engine --> Models["Local model files"]
```

| Component | Responsibility |
| --- | --- |
| `uwp/MainPage.cpp` | Native TV screen and app initialization |
| `uwp/mainpage-api.cpp` | LAN address, server state and provisioning status |
| `uwp/studio/index.html` | Main embedded web workspace |
| `uwp/studio/developer-lab.html` | Developer Lab |
| `uwp/api-server.cpp` | HTTP server and compatible inference routes |
| `uwp/studio-server.inc` | Studio commands, jobs and persistence |
| `uwp/studio-mcp.inc` | Studio connector integration |
| `src/`, `include/xllama/`, `llama.cpp` | Inherited engine and dependencies |

The browser is the control surface; the console executes jobs and stores work. The current Studio scheduler runs one job at a time. Browser disconnection does not stop a running workflow while the application remains active; app suspension or termination is different.

See [Studio implementation details](xai-studio-web-port.md), [HTTP API](api-endpoint.md) and [upstream engine architecture](https://github.com/gianlucamazza/xllama/blob/main/docs/architecture.md). Upstream measurements and historical design decisions are not claims about the current xAI Studio build.
