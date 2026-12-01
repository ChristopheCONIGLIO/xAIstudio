# Using xAI studio

Open the address shown on your Xbox in a browser on the same local network.

## Conversation

Select an installed text model, write a message and send it. Responses stream from the Xbox. The history supports titles, pins, renaming and deletion; the copy icon copies the response. Temperature and system prompt are available in web settings.

## Image

Enter an image description. Advanced options control generation steps and seed. Generated images are stored with their session and can be viewed again in the browser.

## Workflow

1. Create a workflow and add Conversation or Image blocks.
2. Connect the trigger to the blocks and connect compatible outputs to inputs.
3. Configure each block's model and prompt. Use `{{input}}` to include the preceding text.
4. Switch from Edit to Simulation, choose the repeat count and run the workflow.
5. Inspect execution progress and results in Runs.

The Xbox plans and executes the workflow sequentially. The browser does not need to remain open, but the application must stay active on the console. Interrupted jobs do not automatically resume after a console restart.

## Settings

Use the web settings to change language, conversation settings and import compatible models. The Xbox's native Options dialog contains advanced engine and LAN settings, including sampling, context limits, cache and routing controls. Some settings are backend-specific; they do not imply GPU support for every model.

## Storage

Histories, workflows, preferences and results are stored in the application's Xbox LocalState. Browsers connected to the same Xbox share the same workspace. Removing a session removes its saved history; clearing app data or uninstalling may remove models and all saved work.

The separate Remote development interface has its own data and is not required for the Xbox application.
