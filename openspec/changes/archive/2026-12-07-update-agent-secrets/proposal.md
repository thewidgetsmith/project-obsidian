# Proposal

## Why

Orca starts OpenCode itself (`opencode acp`), so `tools/opencode.sh` never
runs and the `{env:LITELLM_*}` variables are never set: OpenCode fails with
"OpenAI-compatible providers require a baseURL". The user works mainly in
Orca, so secrets and the optional-cloud-reviewer switch must reach OpenCode
however it is started.

## What Changes

- `opencode.json` reads the LiteLLM endpoint and key with
  `{file:~/.config/litellm/obsidian.base-url}` and
  `{file:~/.config/litellm/obsidian.api-key}` instead of `{env:NAME}`.
- `tools/opencode.sh` no longer loads secrets: it checks the two files exist
  (and warns if they are readable by others), then starts OpenCode.
- `reviewer-claude` and `reviewer-deepseek` move to
  `.opencode/optional-agents/`; the project plugin
  `.opencode/plugins/cloud-reviewers.js` adds them only when
  `OBSIDIAN_CLOUD_REVIEWERS=1` is set in `~/.config/litellm/obsidian.env`.
- `tools/check-secrets.py` also scans the two secret files and accepts
  `{file:~/.config/litellm/NAME}` in `opencode.json`.
- Agent permissions deny reading the secret files; docs updated.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `dev-tooling`: the secrets check, the agent launcher and the optional cloud
  reviewers.

## Impact

- Changed: `opencode.json`, `tools/opencode.sh`, `tools/obsidian.env.example`,
  `tools/check-secrets.py`, `tools/README.md`, `AGENTS.md`, `README.md`,
  `docs/workflow.md`, `.opencode/agents/auditor.md`.
- New: `.opencode/plugins/cloud-reviewers.js`,
  `.opencode/optional-agents/reviewer-claude.md`,
  `.opencode/optional-agents/reviewer-deepseek.md` (moved from
  `.opencode/agents/`).
- User action: create `~/.config/litellm/obsidian.base-url` and
  `obsidian.api-key` from the values in `obsidian.env`.
- No new third-party dependencies (the plugin uses only Node built-ins).
- HIL (user): an OpenCode chat started by Orca reaches the LiteLLM models;
  with `OBSIDIAN_CLOUD_REVIEWERS=0` the cloud reviewers are absent and with
  `1` they are present after restarting the session.
