# Design

## Context

OpenCode 2.4.5 substitutes `{file:PATH}` (with `~` expanded, trailing newline
trimmed) and `{env:NAME}` in string values of `opencode.json`, but not in
agent Markdown front matter, and not in boolean fields. Orca's chat runs
`opencode acp`, which starts a private `opencode serve --stdio` with Orca's
environment; Orca also sets `OPENCODE_CONFIG_CONTENT` itself (its skill
paths), so the environment cannot carry the reviewer switch either.

## Decisions

### D1. Secrets in files (planner decision)

`~/.config/litellm/obsidian.base-url` and `~/.config/litellm/obsidian.api-key`
hold one value each, mode 600. Both providers in `opencode.json` use them.
`obsidian.env` keeps only non-secret agent settings.

### D2. Cloud-reviewer plugin

A project plugin (`export default { id, setup }`) is loaded however OpenCode
starts. In `setup(ctx)` it reads only the `OBSIDIAN_CLOUD_REVIEWERS` line of
`OBSIDIAN_ENV_FILE` (default `~/.config/litellm/obsidian.env`); when it is
`1`, it parses each `.opencode/optional-agents/*.md` (front matter subset used
by this repo) and creates the agent with
`ctx.agent.transform(r => r.update(name, draft => ...))`. A missing file or any
other value means off. Agents kept in `.opencode/agents/` cannot be removed
this way: they are merged after the plugin's registry, so they live in
`optional-agents/` instead.

### D3. Checked behavior

`opencode debug agents --standalone` with a test `OBSIDIAN_ENV_FILE`:
`0` and missing → no cloud reviewers; `1` → both, with the model, steps,
system prompt and permission rules of their files. OpenCode appends the
shared `opencode.json` rules after an agent's own; for these read-only
reviewers this changes only compound shell commands containing `git commit`
(ask instead of deny).

## Open Questions

None.
