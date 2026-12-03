# Core117 — GitHub Agent protocol v1

## Why

This is a minimal local, conversational file agent. The model decides what file action to take; Core117 owns GitHub access, validation, staging and committing. No model-specific tool-calling schema or Python runtime is needed.

Prior art:
- [Aider edit formats](https://aider.chat/docs/more/edit-formats.html) and [historical editing benchmarks](https://aider.chat/docs/benchmarks.html): whole-file Markdown fences, rather than JSON-escaping source files. This is inspiration, not a guarantee of results on small local models.
- [Hugging Face smolagents MultiStepAgent](https://huggingface.co/docs/smolagents/reference/agents): repeated action/observation loop with a step limit.
- [GitHub Git data REST API](https://docs.github.com/en/rest/git): existing Core117 tree/blob/commit/ref operations. The agent reuses the established write pipeline, not a new Git client.

## Workflow blocks

- **Conversation:** regular free-text response; existing structured-format nodes and old read/write connectors remain supported for compatibility. New nodes default to free text.
- **GitHub Agent:** model, prompt, temperature, optional reasoning budget, connected repository. No output-format field. The connector targets main, as before. The node inspector explains these commands.

## Wire protocol

Exactly one command per model response; stop after each command and wait for its tool observation. Leading/trailing whitespace is accepted. DONE is a standalone final command, never appended to READ, WRITE or DELETE. Combined responses are rejected without executing an operation; the retry names the command to resend without DONE. Paths are relative to the repository, case-sensitive, and must pass Core117 source-path rules. Commands are uppercase.

| Command | Observation / effect |
| --- | --- |
| READ path | Retrieve the full text of an eligible file, including staged versions. |
| WRITE path | On the following line provide one complete Markdown fenced code block. Create a file, or replace a file already read. The change is staged. |
| DELETE path | Stage deletion of an existing file previously read; may cancel a newly staged file. |
| DONE | Publish all staged operations as one commit, or report no changes. |

Example:

~~~~text
WRITE index.html
```html
<!doctype html>
<html><head><title>Demo</title></head><body>Hello</body></html>
```
~~~~

The fence may be backticks or tildes; it must close using the same marker and length. No prose after it. Errors such as invalid paths, malformed fences, missing READ or invalid file structure are returned as tool observations. The model may retry. A complete valid command is accepted even if the API reports a length stop; invalid or unclosed output never becomes a staged write.

## Agent loop

1. Read the branch head and recursive source tree. Filter unsupported, hidden, secret-like, binary and symlink paths using the existing source policy. Send the task, command instructions and a context-bounded file list.
2. Run the LLM with the task, staged change summary, previous assistant/user exchanges and latest observation. The existing API prompt-fit logic may discard oldest messages; the persistent system instructions/task and latest observation remain.
3. Parse a command, execute READ or stage WRITE/DELETE. Return a textual observation or a recoverable error.
4. Repeat, at most 20 model responses. No publish on step-limit, stop or inference failure.
5. On DONE, reuse the existing bundle validator and GitHub write pipeline, with the original snapshot SHA and read-path list. A changed branch head aborts publication rather than forcing it.

Limits: 8 staged operations, 80000 bytes per file, 160000 bytes of staged file content, 512 KiB trace per node, existing 24 MiB workspace quota. An oversized file or context may require a larger model context. Full-file replacement consumes more tokens than diffs; this is intentional for the first implementation. No game-quality or runtime test is imposed, but existing file structural checks (HTML/JSON) remain.

## Diagnostics

Runs and the node inspector retain the model response and tool observation for each step, the input, finish reason, and reported input/output tokens and budget when available. The initial prompt contains the protocol, task and source list. Context can be reduced by the API to fit the loaded model.

A floating overlay above the active workflow block shows an animated triangle, emitted-token rate when available, context occupancy, and agent turn. The prompt token count is measured by the same tokenizer and prompt-fit path used by inference; generated occupancy adds the emitted-token callback count, which may omit non-text tokens. It is not a GPU-memory gauge. The overlay never changes block geometry and is removed when execution ends.

## Acceptance checks

- Trigger -> Conversation: plain text, no format requirement.
- Trigger -> GitHub Agent: create a compact index.html in a test repository; DONE commits once.
- Read existing index.html; replace it; DONE publishes one commit.
- Missing fence / bad path / WRITE without READ: return error, no intermediate commit, allow correction.
- DELETE before READ: rejected. Stop, changed branch or step limit: no publish.
- Verify Runs conversation, live overlay, old workflows, and a small-context failure on Series X/S.

The protocol is Core117-specific; it is not the native Aider protocol or OpenAI function calling. Validate UWP build and console execution before claiming compatibility.

## Remote V57–V60 parity (Xbox)
Command keywords are case-insensitive; optional path labels and matching quotes are normalized. A trailing DONE is ignored after a valid file command and never publishes. READ discards extra model text, returns only the real file or error, and records the raw output in the trace while replaying only the canonical READ into model history. Each observation guides the next action; commands are alternatives, not a checklist. Copy steps exports all raw exchanges and metrics from Runs and node details. The existing native bundle validator and commit safeguards remain.

## Developer Lab overnight campaign
The 20-model filled-context campaign and memory checks are unchanged. Each model is removed from the local model store after its trials, including previously installed matching models. Only the exact benchmark file, its staging files and its completion marker are removed; external or bundled model files are retained. The model catalogue and benchmark results remain. Cleanup errors are recorded and the campaign proceeds. Free enough storage for the first download before starting.
