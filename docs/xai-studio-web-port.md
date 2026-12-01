# Studio architecture

xAI studio is an Xbox UWP application with a C++ inference backend derived from [xllama](https://github.com/gianlucamazza/xllama) and an embedded browser interface.

## Components

- `uwp/MainPage.cpp`: native Xbox welcome screen, initial model provisioning and server URL.
- `uwp/studio/index.html`: embedded web workspace (Conversation, Image, Workflow, Runs, Settings).
- `uwp/api-server.cpp`: HTTP server, static assets and compatible inference routes.
- `uwp/studio-server.inc`: studio commands, job orchestration and persistent storage.
- `src/bridge/` and `include/xllama/`: inherited inference engine.

The browser sends commands; model inference, model imports, workflow scheduling and persistence run on Xbox. No PHP, IndexedDB or localStorage is used by the embedded workspace.

## Local API

GET `/` serves the studio; GET `/health` serves the engine diagnostic. POST `/studio` requires the `X-Studio-Request: 1` header.

Actions include `status`, `start`, `stop`, `load`, `save`, `sessions`, `sessionEdit`, `clearImages`, `prefs` and `prefsSave`. Session editing supports pin, rename and delete. The existing `/v1` and `/api` routes remain available outside an active studio job.

One studio job runs at a time. Workflow execution is topological, starts from the trigger, and checkpoints results after each step. The worker survives browser disconnection, not app suspension or shutdown. An unfinished workflow is marked interrupted on restart.

## Persistence

| LocalState file | Limit |
| --- | --- |
| studio-workflows.json | 24 MiB |
| studio-sessions.json | 64 MiB |
| studio-preferences.json | 8 KiB |

The server uses revision counters and file replacement to coordinate updates. No authentication is implemented; the same-origin marker is not an access-control boundary. Use a trusted LAN.

## Validation

The initial integrated web studio was compiled and exercised on Xbox Series X. Current UI changes and new session editing commands have received JavaScript syntax review but require a new UWP build and console validation.
