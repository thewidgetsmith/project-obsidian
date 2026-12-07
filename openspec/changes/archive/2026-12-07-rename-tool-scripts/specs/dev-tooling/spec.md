# Spec Delta

## MODIFIED Requirements

### Requirement: Shared PlatformIO packages

PlatformIO packages and toolchains SHALL be stored in `PLATFORMIO_CORE_DIR`,
defaulting to `~/.cache/obsidian/platformio`, so every git worktree and every
rebuilt container reuses one download.

#### Scenario: New worktree

- **WHEN** `tools/run-checks.sh` runs in a newly created worktree on a machine that has built before
- **THEN** no platform or toolchain is downloaded again

### Requirement: Single quality gate

`tools/run-checks.sh` SHALL run the steps
secrets, docs, specs, format, rules, lint, build and test, print one `PASS`,
`FAIL` or `SKIP` line per step, and end with `VERIFY PASS` or `VERIFY FAIL`.
Its exit status SHALL be 0 only on `VERIFY PASS`. `tools/format-code.sh`,
`tools/lint-firmware.sh`, `tools/build-firmware.sh` and `tools/run-unit-tests.sh` SHALL run the single
step of the same name. No printed line SHALL exceed `VERIFY_MAX_COLS`
(default 240) characters.

#### Scenario: Everything passes

- **WHEN** every step passes
- **THEN** the output is at most one line per step plus the header and the `VERIFY PASS` line, and the exit status is 0

#### Scenario: A step fails

- **WHEN** a step fails
- **THEN** its line reads `FAIL`, at most `VERIFY_MAX_LINES` (default 25) matching error lines follow it, the full output is in `.verify/<step>.log`, and the exit status is 1

#### Scenario: Board not scaffolded

- **WHEN** `firmware/<board>/platformio.ini` does not exist
- **THEN** that board's lint, build and test steps print `SKIP` and do not fail the run

#### Scenario: Board selection

- **WHEN** no board is given
- **THEN** only boards with uncommitted changes under `firmware/<board>/` are checked, and both boards when `firmware/shared/` changed or nothing under `firmware/` changed

### Requirement: Failure detail on demand

`tools/show-step-errors.sh STEP` SHALL print the first error lines of one step's log with
context, bounded by `-n` lines (default 60), and never the whole log.

#### Scenario: Inspect a failed build

- **WHEN** `tools/show-step-errors.sh build:xiao` runs after a failed build
- **THEN** it prints at most 60 lines, starting with the first error and its context

### Requirement: Project conventions are checked

`tools/check-conventions.py` SHALL check the `AGENTS.md` conventions that compilers
miss and print one `path:line: [rule-id] message` line per violation. A
`rules-ok: <rule-id>` comment on the line or the line above SHALL accept a
deliberate exception.

#### Scenario: Float in ATmega code

- **WHEN** a file under `firmware/atmega/src/` declares a `float`
- **THEN** the rules step fails with an `[avr-float]` line naming the file and line

### Requirement: Review-sized reading tools

`tools/show-diff.sh [RANGE] [PATH]` SHALL print a diff without generated files,
including new untracked files when RANGE is `HEAD`, and SHALL print only a
per-file line count when the diff exceeds `DIFF_MAX_LINES` (default 400) and
no PATH is given. `tools/outline-file.sh FILE` SHALL print at most 80 lines of
functions, types, macros or headings with line numbers.

#### Scenario: Large diff

- **WHEN** `tools/show-diff.sh origin/main...HEAD` covers 2000 changed lines
- **THEN** it prints one line per file with its added and removed line counts

### Requirement: Agent secrets in files

`opencode.json` SHALL read the LiteLLM endpoint and key with
`{file:~/.config/litellm/obsidian.base-url}` and
`{file:~/.config/litellm/obsidian.api-key}`, so OpenCode finds them however it
is started. `tools/start-opencode.sh` SHALL exit non-zero naming a missing or empty
secret file and `tools/obsidian.env.example`, warn when a secret file is
readable by others, and otherwise start OpenCode.

#### Scenario: Missing secret file

- **WHEN** `~/.config/litellm/obsidian.api-key` does not exist
- **THEN** the launcher exits non-zero naming the file and `tools/obsidian.env.example`

#### Scenario: HIL: Started by Orca

- **WHEN** Orca starts an OpenCode chat in the repo
- **THEN** OpenCode reaches the LiteLLM models without `tools/start-opencode.sh`

## REMOVED Requirements

### Requirement: Single toolbox image

**Reason**: Renamed: the project calls the toolbox the "dev container".
**Migration**: Replaced by "Single dev container image", same behavior.

## ADDED Requirements

### Requirement: Single dev container image

All checks SHALL run with the tools from one image defined in
`tools/container/Containerfile`, with PlatformIO and OpenSpec at pinned
versions. Locally the image SHALL run as the `obsidian-dev` distrobox; CI
SHALL run the same image.

#### Scenario: Script started on the host

- **WHEN** a `tools/*.sh` check script is started on the host and the `obsidian-dev` distrobox exists
- **THEN** it re-runs itself inside the distrobox with the same arguments and working directory

#### Scenario: Dev container missing

- **WHEN** a check script is started on the host and the distrobox does not exist
- **THEN** it exits non-zero with one line naming `tools/dev-container.sh create`

#### Scenario: Host tools override

- **WHEN** `OBSIDIAN_HOST_TOOLS=1` is set
- **THEN** the script runs on the host and takes every tool from `PATH`
