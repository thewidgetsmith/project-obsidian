# Development Workflow

How a feature goes from idea to working firmware. Agent rules are in
[AGENTS.md](../AGENTS.md); this page is for the developer driving the agents.

## Roles

| Role | Who | Where | Owns |
| --- | --- | --- | --- |
| **Developer** | you | — | approvals, PR merges, hardware-in-the-loop (HIL) tests |
| **Architect** | Qwen 3.8 27B (OpenCode) | main worktree | OpenSpec changes, PR review, archive — [definition](../.opencode/agents/architect.md) |
| **Orchestrator** | Qwen 3.8 27B (OpenCode) | one Orca worktree per change | carries a change from tasks to a PR — [definition](../.opencode/agents/orchestrator.md) |
| **Helpers** | Qwen 4 35B-A3B (OpenCode) | started by the orchestrator, one task each | plan, implement, review, audit, document — [.opencode/agents/](../.opencode/agents/) |

Every agent runs on local models. Small local models are fast but degrade
with long contexts, so the process keeps their inputs small: a
self-contained `design.md`, one task per helper run, and tools that print one
line per step. You are the senior reviewer: read each change before you
approve it, because no larger model checks the plan.

Two optional cloud reviewers, `reviewer-claude` and `reviewer-deepseek`, can
add a second opinion on each whole change. They are off by default; set
`OBSIDIAN_CLOUD_REVIEWERS=1` in `~/.config/litellm/obsidian.env` to turn them
on (your LiteLLM proxy must serve those models, and they cost API credits).
The plugin `.opencode/plugins/cloud-reviewers.js` reads the setting whenever
OpenCode starts, from Orca or from `tools/start-opencode.sh`; restart the OpenCode
session after changing it.

## The Loop

```mermaid
flowchart TD
    A["1. Architect proposes a change"] --> B{"2. You approve it"}
    B -->|edit| A
    B -->|approved| C["3. Orchestrator, per task: plan → develop → check → review → commit"]
    C --> D["4. Orchestrator: audit + two reviews, docs, push, PR"]
    D --> E["5. Architect reviews the PR; you merge"]
    E --> F["6. You run the HIL checks"]
    F --> G["7. Architect archives the change"]
```

1. **Propose.** On `main`, run `tools/start-opencode.sh`, switch to the
   `architect` agent and ask for a feature. It writes
   `openspec/changes/<change>/` (proposal, delta specs, design, tasks) and
   validates it.
2. **Approve.** Read `proposal.md` and the `design.md` Open Questions. Answer
   them, or approve.
3. **Apply.** Create an Orca worktree for the change, run
   `tools/start-opencode.sh` in it and ask: `Apply OpenSpec change <change-id>.`
   Follow it from the Orca board; it marks the worktree "needs you" when it
   stops.
4. **PR.** After every task, the orchestrator runs a security audit and an
   independent review (plus the cloud reviews, if enabled), updates docs,
   pushes the branch and opens a PR whose body lists the HIL checks.
5. **Review and merge.** Ask the architect to review the PR against the
   design; you merge.
6. **HIL.** Flash and test on the rover using the PR's HIL checklist.
7. **Archive.** The architect runs the `openspec-archive-change` skill,
   merging the delta specs into `openspec/specs/` (the record of what the
   firmware does). You commit.

## Secrets

Agent configuration in the repo holds no secrets. `opencode.json` reads the
LiteLLM endpoint and key from two one-line files outside the repo, so
OpenCode finds them however it is started (Orca, `tools/start-opencode.sh` or a
plain `opencode`):

```
mkdir -p ~/.config/litellm
cp tools/obsidian.env.example ~/.config/litellm/obsidian.env   # agent settings
printf '%s\n' 'https://litellm.example.com/v1' > ~/.config/litellm/obsidian.base-url
printf '%s\n' 'YOUR-LITELLM-VIRTUAL-KEY' > ~/.config/litellm/obsidian.api-key
chmod 600 ~/.config/litellm/obsidian.*
```

`tools/run-checks.sh` (step `secrets`) fails if any value from those files, or
anything shaped like a key, appears in the repo.

## Current Changes

| Change | Depends on | Was |
| --- | --- | --- |
| `add-xiao-foundation` | — | spec 001 |
| `add-atmega-foundation` | — | spec 002 |
| `add-uart-protocol` | both foundations | spec 003, part 1 |
| `add-atmega-command-handler` | `add-uart-protocol` | spec 003, part 2 |
| `add-xiao-link-manager` | `add-atmega-command-handler` | spec 003, part 3 |
| `add-battery-telemetry` | `add-xiao-link-manager` | spec 003, part 4 |

`openspec list` shows progress; `openspec view` gives a dashboard. Feature
order: [roadmap.md](roadmap.md).

## Guardrails

- `tools/run-checks.sh` is the definition of done for agents and CI alike.
- Each agent's permissions are in its front matter in `.opencode/agents/`; shared
  defaults in `opencode.json` (agents can't edit either). Only the
  orchestrator commits and pushes, and only to its change branch.
- Specs change only through a change you approve; `docs/hardware/` only when
  you confirm the wiring.
