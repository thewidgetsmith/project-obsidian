# Spec Delta

## MODIFIED Requirements

### Requirement: No secrets in the repo

`tools/check-secrets.py` SHALL fail when a tracked or unignored file contains
a key-shaped string, a literal `apiKey` or `baseURL` in `opencode.json`
(anything but `{env:NAME}` or `{file:~/.config/litellm/NAME}`), or any value
or hostname from the local secret files: `~/.config/litellm/obsidian.base-url`,
`~/.config/litellm/obsidian.api-key`, and each `NAME=VALUE` in
`~/.config/litellm/obsidian.env`. Findings SHALL name the file, line and
variable but never print the secret.

#### Scenario: Hostname leaked into a doc

- **WHEN** a Markdown file contains the hostname from `~/.config/litellm/obsidian.base-url`
- **THEN** the secrets step fails with `[env-value] value of LiteLLM base URL` and the value is not printed

#### Scenario: Literal key in agent config

- **WHEN** `opencode.json` sets `apiKey` to a literal string
- **THEN** the secrets step fails with a `[config-literal]` line

## REMOVED Requirements

### Requirement: Agent launcher loads secrets

**Reason**: Orca starts OpenCode without the launcher, so secrets passed
through the environment never arrive.
**Migration**: Put the endpoint and key in `~/.config/litellm/obsidian.base-url`
and `~/.config/litellm/obsidian.api-key`; see "Agent secrets in files".

## ADDED Requirements

### Requirement: Agent secrets in files

`opencode.json` SHALL read the LiteLLM endpoint and key with
`{file:~/.config/litellm/obsidian.base-url}` and
`{file:~/.config/litellm/obsidian.api-key}`, so OpenCode finds them however it
is started. `tools/opencode.sh` SHALL exit non-zero naming a missing or empty
secret file and `tools/obsidian.env.example`, warn when a secret file is
readable by others, and otherwise start OpenCode.

#### Scenario: Missing secret file

- **WHEN** `~/.config/litellm/obsidian.api-key` does not exist
- **THEN** the launcher exits non-zero naming the file and `tools/obsidian.env.example`

#### Scenario: HIL: Started by Orca

- **WHEN** Orca starts an OpenCode chat in the repo
- **THEN** OpenCode reaches the LiteLLM models without `tools/opencode.sh`

### Requirement: Optional cloud reviewers

`reviewer-claude` and `reviewer-deepseek` SHALL be defined in
`.opencode/optional-agents/` and SHALL exist in an OpenCode session only when
`OBSIDIAN_CLOUD_REVIEWERS=1` is set in `~/.config/litellm/obsidian.env` (or
the file named by `OBSIDIAN_ENV_FILE`); a missing file or any other value
SHALL mean off. The setting SHALL be read by the project plugin
`.opencode/plugins/cloud-reviewers.js`, which reads no other value from that
file.

#### Scenario: Off by default

- **WHEN** OpenCode lists its agents and the setting is absent
- **THEN** neither `reviewer-claude` nor `reviewer-deepseek` is listed

#### Scenario: On

- **WHEN** OpenCode lists its agents with `OBSIDIAN_CLOUD_REVIEWERS=1`
- **THEN** both are listed with the model, steps, prompt and permissions of their files
