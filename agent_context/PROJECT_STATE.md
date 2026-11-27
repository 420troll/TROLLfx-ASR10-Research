# Project state

- **Project:** TROLLfx ASR-10 experimental Force plugin and emulator.
- **Active worktree:** `/home/gamer/worktrees/asr10-touchscreen-first`.
- **Branch/code baseline:** `feature/asr10-touchscreen-first`, latest product commit `2cbe369` (`Fix touchscreen Q-Link manifest provenance`). The tracked tree was clean at inspection; pre-existing `force_plugin/dist/candidates/` is untracked and must be preserved.
- **Separate release worktree:** `/home/gamer/worktrees/asr10-v11-experimental`, branch `release/asr10-v1.1-experimental`, HEAD `cf227a6`. Do not build, checkout, or edit it. `asr10-force-release-v1` is another distinct worktree.

## Current touchscreen implementation

Two fixed SDK pages: MAIN (FX Slot, Wet/Dry, Host Bypass touch switch, Input/Output Gain) and EFFECT (HALL DECAY, dynamic EDIT bank and slots). HALL decay directly uses stable VST parameter 29. EDIT slots are shown only where verified route availability flags permit. HALL slot index48 duplicates index29 and rejects writes, so it is hidden; index49 is the verified HFD 31/32 route. Public parameter count/order and saved-state ABI remain 64 entries. All Screen and Program Q-Link maps in the candidate are `-1`; touchscreen widgets remain bound to VST parameters.

## Candidate and blockers

Preserve `/home/gamer/worktrees/asr10-touchscreen-first/force_plugin/dist/candidates/1.1.0-candidate-f159ea5c7489-20261127T061341.112592Z/`. Its manifest identifies source `2cbe369`, inputs SHA-256 `f159ea5c748996872891ca623d059b1fa626ef3c425af664f3d8c069302cd5b5`, `playable: false`, and gate `BLOCKED_ON_FORCE_EDITOR_VALIDATION`. Native/package binary checks and SDK validation pass. Exact ARM32 binary QEMU is not tested; physical Force UI/touch/state recall is not run. Candidate hashes and evidence distinctions are in `ARTIFACT_INDEX.md`.

## Next work

Keep the implementation touch-first and ABI-stable. Resolve the exact-candidate ARM32 QA gap without modifying the frozen artifact, then complete authorized physical Force validation for touch bypass, conditional visibility, page fit, project recall, and any actual Q-Link behavior. See `NEXT_TASKS.md`. No DSP changes are required for the current UI task.
