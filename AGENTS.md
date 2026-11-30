# ASR-10 project agent instructions

At startup, confirm `git rev-parse --show-toplevel` and branch. For touchscreen-first work use `/home/gamer/worktrees/asr10-touchscreen-first` on `feature/asr10-touchscreen-first`; do not confuse it with ESP Lab/Force SDK, the V1.1 release worktree, or other research worktrees.

Read `agent_context/PROJECT_STATE.md`, then the relevant `DEVELOPMENT.md` or `QA.md`. Consult the linked evidence and `KNOWN_FACTS.md` before broader searches. Preserve pre-existing untracked `force_plugin/dist/candidates/` and never rebuild into or edit the frozen V1.1 candidate. Do not switch branches in dirty worktrees or use `git reset`/`git clean`.

Keep the touchscreen change limited to the stable VST ABI and verified presentation/routing behavior. Update only affected context entries after significant work. Distinguish verified emulator/desktop/package evidence from physical Force evidence. Do not add private ROMs, factory captures, assets, credentials, or logs. No device deployment without explicit authorization.


# ASR-10 production rules

- Source of documented inventory: docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json (manual-derived, not an exhaustive independently verified specification). Reconcile shared modulation controls, cross references, variation and bus applicability before claiming completeness. Preserve unknown defaults as unknown.
- Start each effect with its complete inventory, not its recovered mapping subset. Report missing IDs, original ranges and mapping evidence. Host Mix is distinct from original internal effect levels.
- Never add a live no-op knob or guess register destinations. Bounded experimental mappings may be tested when destination, coefficient safety and evidence are recorded. Never promote them to verified without listening.
- Generate Windows VST3 and Force VST2 from the same canonical definitions, immutable mapping tables and production DSP revision. PC listening first; Force final validation. Do not auto-install or overwrite approved builds.
- Keep original ES5510 execution, low CPU/memory overhead, no allocation or I/O in the callback. Investigate actual wet output, applied register values and audible parameter response separately from successful compilation.
- Prefer existing evidence and scripts over repeated audits. Batch related controls. Use selected-slot builds and concise reports. Do not create redundant agents for routine tasks.
- The generator reports documented and implemented controls separately. Use --require-catalog-coverage for checking effect-specific catalog completeness; this does not establish shared controls or hardware approval. Experimental builds remain possible without that flag.
- Tests must derive control counts from inventory and actual definitions; do not hard-code pilot counts. Keep factory assets and proprietary captures local.
- Preserve previous releases and local uncommitted changes. Work in an isolated branch and report exact commit, tests and unresolved limitations.

## Active complex-effect production assignment (supersedes touchscreen-first defaults for this branch)
Read docs/ASR10_CODEX_ONE_RESTART_HANDOFF.md and docs/ASR10_COMPLEX_EFFECT_PC_FIRST_PILOT.md. Work in an isolated worktree based on fix/factory-parameter-completeness. Start ROM-10 CHOR+REV+DDL, then ROM-35 EQ+FLNGR+DDL. These are complete-effect pilots, not one-control build exercises. Recover original routing, all applicable internal mix/feedback/modulation controls, all variations, and original full editable ranges. Prioritize existing local firmware captures and research branches. Do not use catalog count 594 as a final completeness denominator: cross-reference expansion, grouped L/R controls, variation-dependent fields and shared modulation still require reconciliation. Deliver Windows VST3 listening candidates early, with explicit missing/provisional control lists; user acceptance first. No Force installation or exhaustive offline test gates. Preserve approved releases and use one shared production runtime. Keep GitHub checkpoints small and report exact binary paths, commits, functional/missing controls and blockers. Do not claim implementation of controls from documentation alone.
