# Local HTTP API

The embedded server is intended for a trusted private network. The default browser address is `http://<xbox-ip>:11434`; use the address displayed on the console. It does not authenticate clients. Never expose it to the internet.

## Studio

| Method | Path | Purpose |
| --- | --- | --- |
| GET | `/` | Embedded browser workspace |
| GET | `/health` | Engine diagnostics |
| GET | `/v1/models` | Available models |
| POST | `/studio` | Studio actions (requires `X-Studio-Request: 1`) |

The Studio request marker is not authentication. See [Studio implementation details](xai-studio-web-port.md).

## Compatible inference routes

The inherited server implements selected OpenAI-style and Ollama-style routes, including `/v1/chat/completions`, `/v1/embeddings`, `/v1/images/generations`, `/api/chat`, `/api/generate`, `/api/tags` and `/api/embed`. Supported operations depend on the loaded model and engine state; compute routes can be unavailable while a Studio job is active. Full compatibility with third-party clients is not asserted.

```sh
curl http://<xbox-ip>:11434/health
curl http://<xbox-ip>:11434/v1/models
```

For engine-level protocol details see the [original xllama API reference](https://github.com/gianlucamazza/xllama/blob/main/docs/api-endpoint.md). Its release-specific examples and compatibility claims are historical upstream evidence. Consult the current `uwp/api-server.cpp` implementation when behavior differs.

[Security](SECURITY.md) · [Console validation](release-readiness.md)
