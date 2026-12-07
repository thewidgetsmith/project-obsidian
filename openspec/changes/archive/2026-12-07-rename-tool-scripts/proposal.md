# Proposal

## Why

Names like `tools/test.sh` or `tools/log.sh` don't say what they test or show.
Descriptive names help the user and the small local models, which pick tools
by name. `tools/check.sh` and `tools/verify.sh` were the same script under two
names. The dev environment was called "toolbox" in some places and "dev
container" in others.

## What Changes

| Old | New |
| --- | --- |
| `tools/verify.sh`, `tools/check.sh` | `tools/run-checks.sh` (one script) |
| `tools/test.sh` | `tools/run-unit-tests.sh` |
| `tools/build.sh` | `tools/build-firmware.sh` |
| `tools/lint.sh` | `tools/lint-firmware.sh` |
| `tools/format.sh` | `tools/format-code.sh` |
| `tools/log.sh` | `tools/show-step-errors.sh` |
| `tools/diff.sh` | `tools/show-diff.sh` |
| `tools/outline.sh` | `tools/outline-file.sh` |
| `tools/pr.sh` | `tools/open-pull-request.sh` |
| `tools/opencode.sh` | `tools/start-opencode.sh` |
| `tools/container.sh` | `tools/dev-container.sh` |
| `tools/check-docs.py` | `tools/check-doc-links.py` |
| `tools/check-rules.py` | `tools/check-conventions.py` |

- "toolbox" becomes "dev container" in docs, comments and messages; the
  image marker `/etc/obsidian-toolbox` becomes `/etc/obsidian-dev-container`
  (`tools/lib/env.sh` accepts both until the image is rebuilt).
- Every reference is updated: `AGENTS.md`, agent prompts, `opencode.json`,
  CI, docs, `openspec/config.yaml` and the open changes. No aliases for the
  old names. Archived changes stay as written.
- Unchanged: `tools/check-secrets.py`, `tools/lib/env.sh`, the `obsidian-dev`
  distrobox name, step names (`build:xiao`) and the `VERIFY PASS` line.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `dev-tooling`: script names and "dev container" wording.

## Impact

- Renamed files in `tools/`; references in about 50 files.
- No behavior change and no new dependencies.
- HIL (user): none. Optional: `tools/dev-container.sh recreate` to bake the new marker into the image.
