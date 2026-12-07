# Tasks

Implemented by Claude Code at the user's request: OpenCode agents may not edit `tools/`, `.opencode/` or `opencode.json`.

## 1. Rename

- [x] 1.1 Rename the scripts per the proposal table and merge `tools/check.sh` into `tools/run-checks.sh`.
- [x] 1.2 Replace "toolbox" with "dev container" and update the image marker per design D3.
- [x] 1.3 Update every reference outside `openspec/changes/archive/`; `tools/run-checks.sh` ends with `VERIFY PASS`.

## 2. After archive

- [x] 2.1 In `openspec/specs/dev-tooling/spec.md`, change "pinned toolbox image" in the Purpose to "pinned dev container image" (a delta can't change the Purpose).

## HIL checks (user)

None.
