# ASR-10 project agent instructions

At startup confirm repository root, current branch, worktree and HEAD.
Preserve user changes, approved binaries and private assets; never reset/clean
dirty worktrees or overwrite accepted releases. No device deployment without
explicit authorization. Do not commit proprietary ROMs, firmware, captures,
factory assets, credentials or private logs.

## Standalone factory effect development (current production workflow)

Read [the canonical standalone production handoff](docs/ASR10_STANDALONE_PRODUCTION_HANDOFF.md)
first. It defines source precedence, local evidence export, host automation
policy, shared architecture, PC-first acceptance and ROM-10 reference.
Use the explicitly selected standalone effect branch; do not switch into
the legacy touchscreen worktree based on old context files.

## Legacy collection / touchscreen work only

For tasks explicitly targeting feature/asr10-touchscreen-first, use
/home/gamer/worktrees/asr10-touchscreen-first and the historical
agent_context/PROJECT_STATE.md, DEVELOPMENT.md or QA.md, and KNOWN_FACTS.md.
Their current-task and ABI constraints apply only to that collection.
Preserve untracked force_plugin/dist/candidates/ and the frozen V1.1 release.
Do not reuse collection-specific parameter counts or ABI for standalone effects.

Keep the legacy collection touchscreen work limited to its verified
presentation/routing contract. Do not conflate legacy collection candidates
with accepted standalone releases.

## Mandatory original OS research methodology (2026-12-03)

Before any firmware research, read the [canonical Original OS research policy](https://github.com/420troll/TROLLfx-ASR10-Research/blob/research/all-rom-firmware-evidence/docs/ORIGINAL_OS_RESEARCH_POLICY.md). Original execution and callback tracing takes precedence over guessed arithmetic. Use the shared Python planner/manifest validator at `tools/research/original_os_workflow.py` (canonical copy on `research/all-rom-firmware-evidence`). Review existing captures before new probes, and report exact evidence pins and limitations. This applies to all 50 ROMs and all variation positions.
