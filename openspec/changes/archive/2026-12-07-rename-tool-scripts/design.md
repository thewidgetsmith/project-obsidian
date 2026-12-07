# Design

## Context

Pure rename. The names were chosen with the user: a verb plus what it acts on.

## Decisions

### D1. One gate script

`tools/check.sh` only exec'd `tools/verify.sh`; both become
`tools/run-checks.sh`. The step wrappers (`run-unit-tests.sh`,
`build-firmware.sh`, `lint-firmware.sh`, `format-code.sh`) exec it with
`--only <step>` as before.

### D2. No aliases (planner decision)

Old names are removed, not kept as links, so stale prompts fail loudly
instead of drifting.

### D3. Image marker

`in_dev_container` in `tools/lib/env.sh` tests `/etc/obsidian-dev-container`
or the old `/etc/obsidian-toolbox`, so an image built before the rename keeps
working until it is recreated.

## Open Questions

None.
