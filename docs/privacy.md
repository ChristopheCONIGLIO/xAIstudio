# Privacy — xAI studio

xAI studio is designed for local AI inference on an Xbox in Developer Mode. It is maintained by [ChristopheCONIGLIO](https://github.com/ChristopheCONIGLIO).

## Local data

Prompts, conversations, generated images, workflow definitions, execution results, preferences, model files and diagnostic logs are stored on the console. The embedded web interface sends requests to the Xbox; it does not require a cloud AI account.

## Network access

The application downloads model files from sources listed in its model catalogue, such as Hugging Face and GitHub. Those services receive normal download-request information under their own privacy policies.

The local HTTP server starts automatically. It does not authenticate users, and any reachable device on the network may be able to access the workspace or use its compute. Do not expose it on an untrusted network or to the internet.

## Control your data

Delete sessions and workflows in the interface. Clear the application's data or uninstall it to remove local files, including models and saved work. Generated output can be inaccurate or unsuitable; review it before use.

Questions: [xAI studio repository](https://github.com/ChristopheCONIGLIO/xAIstudio).
