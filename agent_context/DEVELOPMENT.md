# Development shortcut

First verify this is `/home/gamer/worktrees/asr10-touchscreen-first` on `feature/asr10-touchscreen-first`. Preserve the untracked `force_plugin/dist/candidates/` folder and the separate frozen V1.1 release worktree. Read `PROJECT_STATE.md` and [`ASR10_TOUCHSCREEN_FIRST_V1.md`](../docs/ASR10_TOUCHSCREEN_FIRST_V1.md).

## Relevant files

- Skin: `force_plugin/ui.json`; build/manifest: `force_plugin/tools/build_release.py`, `force_plugin/tools/build_candidate.sh`.
- Plugin/UI routing: `force_plugin/src/ASR10FXCollection.cpp`.
- Focused contract tests: `force_plugin/tools/test_catalog.py`, `tools/force_simulator/tests/test_skin_layout.py`, `tools/force_simulator/tests/test_native_integration.py`.
- Evidence: `docs/ASR10_TOUCHSCREEN_LAYOUT_REVIEW_V1.md`, `docs/ASR10_STATIC_GUI_PACKAGE_VALIDATION_V1.md`.

## Constraints/current task

Keep the VST 64-parameter ABI, IDs, ordering, saved chunks and DSP unchanged. Keep MAIN/EFFECT fixed; HALL decay uses index29; hide HALL index48; preserve verified index49 route. Use existing availability flags for visibility only. Hardware maps remain unassigned in Screen/Program modes. Current implementation is committed through `2cbe369`; no tracked source edits are pending in this worktree. Next productive step is to close the exact-candidate ARM32 verification gap without rebuilding over the frozen candidate, then prepare for device validation when authorized. Do not import ESP Lab findings or redo the queue investigation absent contradictory evidence.

For exact focused commands see `BUILD_COMMANDS.md`. Update only affected context files after a significant code change.
