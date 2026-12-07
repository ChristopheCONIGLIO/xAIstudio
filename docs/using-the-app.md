# Using xAI Studio

Start the Xbox application, then open its displayed HTTP address from a browser on the same trusted local network. No PC-side installation is required.

![xAI Studio running on an Xbox Series X with its local browser address](screenshots/09-xbox-setup.webp)

*The Xbox hosts both the AI runtime and the browser interface.*

## Chat

Select an installed language model and send a message. The console streams responses to the browser. Conversations remain on the Xbox. Use the history controls to pin, rename or delete a conversation. Code blocks support basic syntax highlighting and copying.

![Chat home with Qwen3.5 4B selected](screenshots/01-chat-home.webp)

For supported models, select a thinking mode next to Send:

| Mode | Behavior |
| --- | --- |
| Off | Direct answer without requested reasoning; default for compatible models. |
| Limited | 256 reasoning tokens when supported; otherwise low reasoning effort. |
| Auto | Reasoning without a specific token cap, within model and context limits. |

On 7 December 2026, Qwen3.5 4B (Q4_K_M · GPU) answered a black-hole question in Off mode and generated HTML/JavaScript code in Limited mode. The code-generation screenshot showed an instantaneous rate of 24.0 tok/s, not a benchmark average.

![Qwen3.5 answering a black hole question in Off mode](screenshots/02-chat-answer.webp)

*Example: a five-step explanation with Thinking set to Off.*

![Qwen3.5 generating Snake game source code in Limited mode](screenshots/03-chat-thinking-code.webp)

*Example: HTML and JavaScript generation with Thinking set to Limited.*

## Image

Enter an image prompt and select an installed compatible image model. Advanced controls include generation steps and seed. Generated images are saved with their session. Click a thumbnail to open the full-screen viewer. Use the wheel or plus/minus controls to zoom, drag to move around, and Fit to reset. Close with the cross or Escape. Download saves the image.

![Image workspace displaying a generated Xbox controller](screenshots/04-image-generation.webp)

## Audio

Use speech recognition to transcribe a WAV file or text-to-speech to generate audio. Supported formats, size limits and available models depend on the installed package.

## Automate

Create a workflow, connect the trigger and compatible nodes, configure their models and prompts, then switch to Simulation and run it. Active nodes and connections show progress. Use Runs to inspect output and execution details; a red indicator signals unread run results. Image outputs use the same interactive viewer. A physical Series X test screenshot recorded one completed image output in 10.0 seconds. Workflows are designed to keep executing when the browser is closed, provided the Xbox application stays active. Unattended execution has not been fully validated. Jobs execute sequentially and do not automatically resume after a console restart.

![Workflow editor with connected conversation, GitHub, speech and image nodes](screenshots/05-workflow-editor.webp)

*Visual workflow editor.*

![Image workflow running in Simulation mode](screenshots/06-workflow-running.webp)

*Active workflow simulation.*

![Completed image workflow with a generated car illustration](screenshots/07-workflow-result.webp)

*Completed run with one final output and a reported duration of 10.0 seconds.*

Optional GitHub integration requires a dedicated repository and a narrowly scoped token. Review generated changes; workflow actions can write commits to the configured repository.

## Models and settings

Open Settings → Model library. **Explore** searches Hugging Face directly: search for a GGUF model, choose a compatible file and download it onto the Xbox. Return to **Installed** to select or manage downloaded models. **Verified** shows curated model candidates and available test information. Not all GGUF models fit the console or support every feature. The installed model library screenshot shows Qwen3.5 4B (Q4_K_M · GPU), SD-Turbo (image · GPU fp16) and Whisper base (CPU · speech-to-text). Use Test for a short inference check, not a full benchmark.

![Installed model library with Qwen3.5, SD-Turbo and Whisper](screenshots/08-model-library.webp)

## Data

The Xbox stores models, conversations, workflows, preferences and results. Browsers connected to the same console share the workspace. Deleting a session removes its saved history; clearing application data or uninstalling may remove models and all saved work.

The local HTTP server is not authenticated. Use a trusted LAN and never expose it to the internet.
