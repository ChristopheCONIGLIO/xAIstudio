# Using xAI Studio

Start the Xbox application, then open its displayed HTTP address from a browser on the same trusted local network. No PC-side installation is required.

## Chat

Select an installed language model and send a message. The console streams responses to the browser. Conversations remain on the Xbox. Use the history controls to pin, rename or delete a conversation. Code blocks support basic syntax highlighting and copying.

For supported models, select a thinking mode next to Send:

| Mode | Behavior |
| --- | --- |
| Off | Direct answer without requested reasoning; default for compatible models. |
| Limited | 256 reasoning tokens when supported; otherwise low reasoning effort. |
| Auto | Reasoning without a specific token cap, within model and context limits. |

On 7 December 2026, Qwen3.5 4B (Q4_K_M · GPU) answered a black-hole question in Off mode and generated HTML/JavaScript code in Limited mode. The code-generation screenshot showed an instantaneous rate of 24.0 tok/s, not a benchmark average.

## Image

Enter an image prompt and select an installed compatible image model. Advanced controls include generation steps and seed. Generated images are saved with their session. Click a thumbnail to open the full-screen viewer. Use the wheel or plus/minus controls to zoom, drag to move around, and Fit to reset. Close with the cross or Escape. Download saves the image.

## Audio

Use speech recognition to transcribe a WAV file or text-to-speech to generate audio. Supported formats, size limits and available models depend on the installed package.

## Automate

Create a workflow, connect the trigger and compatible nodes, configure their models and prompts, then switch to Simulation and run it. Active nodes and connections show progress. Use Runs to inspect output and execution details; a red indicator signals unread run results. Image outputs use the same interactive viewer. A physical Series X test screenshot recorded one completed image output in 10.0 seconds. The Xbox continues executing a workflow when the browser is closed, provided the application stays active. Jobs execute sequentially and do not automatically resume after a console restart.

Optional GitHub integration requires a dedicated repository and a narrowly scoped token. Review generated changes; workflow actions can write commits to the configured repository.

## Models and settings

Open Settings → Model library. Installed lists models already on the console; Verified lists curated candidates and available benchmark context information; Explore searches Hugging Face. The installed model library screenshot shows Qwen3.5 4B (Q4_K_M · GPU), SD-Turbo (image · GPU fp16) and Whisper base (CPU · speech-to-text). Use Test for a short inference check, not a full benchmark.

## Data

The Xbox stores models, conversations, workflows, preferences and results. Browsers connected to the same console share the workspace. Deleting a session removes its saved history; clearing application data or uninstalling may remove models and all saved work.

The local HTTP server is not authenticated. Use a trusted LAN and never expose it to the internet.
