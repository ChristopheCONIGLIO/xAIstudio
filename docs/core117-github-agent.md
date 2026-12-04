# Core117 — GitHub MCP Agent

## Architecture

Core117 owns inference, GitHub authentication, tool discovery, validation and workflow persistence on the Xbox. The embedded browser only configures and observes jobs. The GitHub MCP server is the official remote endpoint at https://api.githubcopilot.com/mcp/ (see https://github.com/github/github-mcp-server). The PAT stays in the console process and is never included in the model prompt. The former READ/WRITE/DONE protocol is legacy code, not the current GitHub Agent.

## Protocol

Initialize the MCP session, discover the tools with tools/list, and expose six selected tools: get_file_contents, search_code, list_branches, create_branch, push_files, get_commit. Tool schemas are compacted for the local model; real tool calls are dispatched through tools/call. Auto tries native tool calling first, then JSON system and JSON user modes only before a tool has been executed. Explicit modes are also available. Raw reasoning is separated from the final response; where supported the default workflow reasoning budget is zero.

The model receives the repository, task, compact schemas, and real observations. It may inspect the directory, read AGENTS.md, read files, and publish via push_files. The model must read existing files before replacement. New files are checked against the repository. Scope is restricted to the configured repository; writes only target main or a branch created during the run. Sensitive paths and incomplete HTML/JSON are rejected. There is no force-push or implicit deletion tool. A write with uncertain status stops the run and must be checked before retrying.

Initial generation budget is min(4096, max(256, context/3)); up to two retries double the budget, bounded by the configured context and 16384 tokens. A length stop never dispatches a tool. An explicit commit reference is required for a successful coding run; read-only tasks are not currently treated as success. Successful writes are immediately published by MCP, not staged until a final DONE; a later failure cannot undo an earlier commit. Limits: 20 model responses, 8 changed files, 80000 bytes per file, 160000 bytes total, 512 KiB trace. The official MCP push_files API does not expose a branch-head compare-and-swap lease, so concurrent external edits must be avoided.

## Model configuration and diagnostics

Installed imported GGUF models have an editable context setting in Model Library. Changing it does not download the model again and unloads the old resident session if needed. The configured value is subject to the engine's memory admission and trained-context cap. Chat and workflow reasoning controls expose Auto, Off and Limited (256 tokens); exact limits depend on model support. Conversation reasoning appears in a separate folded Thinking panel, including persisted sessions.

Runs retain per-step input, model output, tool result, budget and finish reason. Input/output counters are cumulative; maximum observed context is a separate metric. The developer benchmark never sends real GitHub requests.

## Developer Lab v7

A 512 MB host-memory safety margin is applied to estimates. CPU and GPU contexts are searched with estimates first and real generation at 95% occupancy. GPU speed requires observed decode dispatches. A failed high trial steps down and refines the boundary. After a hard interruption one reduced-context retry is permitted; a second interruption skips the model. Code, recall, MCP and MCP + AGENTS.md are evaluated separately at the validated context; the already validated 95% recall response is reused instead of repeating a long prefill. AGENTS.md tests require 8192 tokens. The six MCP tools are simulated in native/system/user modes where supported. CPU score is validated context times CPU tokens/s. CPU/GPU speed is compared at a shared verified context when available. Model size, RAM and estimated components are reported. The existing cleanup policy removes matching local benchmark GGUF files, including preinstalled matches, while retaining catalogue records and results.

## Verification

Remote V63 succeeded on Qwen3.5-4B-IQ4_NL (32K configured) in native MCP mode with a real GitHub commit. This port requires a UWP build and console tests before equivalent native runtime behavior can be claimed. Smoke-test native and fallback MCP, truncation retries, failed/uncertain writes, context setting, persistent reasoning, workflow edits during saves, and a short Developer Lab campaign on Series X/S.
