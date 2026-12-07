# Tasks

Implemented by Claude Code at the user's request: OpenCode agents may not edit `tools/`, `.opencode/` or `opencode.json`.

## 1. Secrets

- [x] 1.1 Read the LiteLLM endpoint and key in `opencode.json` from `~/.config/litellm/obsidian.base-url` and `obsidian.api-key`; deny agents reading them.
- [x] 1.2 Update `tools/opencode.sh`, `tools/obsidian.env.example` and `tools/check-secrets.py` per design D1.

## 2. Cloud reviewers

- [x] 2.1 Move `reviewer-claude` and `reviewer-deepseek` to `.opencode/optional-agents/` and add `.opencode/plugins/cloud-reviewers.js` per design D2.

## 3. Docs

- [x] 3.1 Update `AGENTS.md`, `README.md`, `docs/workflow.md`, `tools/README.md` and `.opencode/agents/auditor.md`.

## HIL checks (user)

- After creating the two secret files, an OpenCode chat started by Orca answers using `litellm/local-qwen-3.8-27b`.
- With `OBSIDIAN_CLOUD_REVIEWERS=0` (or unset), the orchestrator's helpers do not include `reviewer-claude` or `reviewer-deepseek`; with `1`, after restarting the session, they do.
