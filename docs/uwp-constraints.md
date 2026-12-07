# Xbox resource constraints

xAI Studio runs inside a UWP application on Xbox in Developer Mode. Available memory, CPU/GPU scheduling, storage and supported operators depend on the device, app designation, model format, quantization and context length.

- Xbox Series X: the initial embedded Studio was tested; the current package still needs console validation.
- Xbox Series S: compatibility and performance for this fork remain unverified.
- A model that downloads successfully may still fail to load or generate a valid response.
- Larger contexts consume additional memory. A successful allocation is not proof of correct inference.
- CPU/GPU speed and model compatibility should be recorded against the exact package, model and console used.
- Keep the Xbox application active while jobs are executing; do not assume background operation when the console suspends the app.

The [original xllama UWP constraints documentation](https://github.com/gianlucamazza/xllama/blob/main/docs/uwp-constraints.md) contains detailed engineering research and platform measurements. Those results are not measured xAI Studio performance.

See [console validation](release-readiness.md) and [architecture](architecture.md).
