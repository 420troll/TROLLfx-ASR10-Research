# QA shortcut

Confirm the target worktree/branch first. Never mutate the frozen candidate while testing. Read [`ASR10_TOUCHSCREEN_FIRST_V1.md`](../docs/ASR10_TOUCHSCREEN_FIRST_V1.md) and [`ARTIFACT_INDEX.md`](ARTIFACT_INDEX.md).

## Focused checks

- Skin contract and candidate manifest: `python3 force_plugin/tools/test_catalog.py`.
- Layout/hit zones/visibility: `python3 -m unittest discover -s tools/force_simulator/tests -p test_skin_layout.py -v`.
- Native callback route when SDK and authorized local factory packages are available: run the focused test command in `BUILD_COMMANDS.md`; do not put package paths/data in tracked reports.
- Candidate hardware-architecture evidence: exact-candidate ARM32 QEMU is currently untested. Do not substitute a historical binary report.

## Expected behavior

Two pages MAIN/EFFECT; 64 stable parameters; index29 changes HALL decay 0–99; index48 hidden and no duplicate write; index49 routes the verified HFD 31/32 setting; unsupported edit slots have no touch knob; selection/state remain stable; all Screen/Program Q-Link assignments are `-1`. Check the current source and report before relying on a historical candidate result.

## Evidence boundaries and acceptance

- Source/layout simulation: validates skin model, preview geometry and conditions, not firmware rendering.
- Native VST callbacks/audio: validates routes/state/audio in the native test host.
- ARM binary/QEMU: validates architecture/runtime for the exact binary tested, not Force hardware.
- Package: validates files/hashes/manifest and SDK schema, not install or device behavior.
- Hardware: required to claim Force page fit, touch behavior, Q-Link dispatch, visibility refresh, save/restore and device audio/performance.

Candidate acceptance requires reproducible source/input hashes, SDK validation with zero errors/warnings, focused native/UI checks, exact ARM32 validation, consistent package hashes and no unresolved software failures. V1.1 candidate remains blocked on exact-binary QEMU and physical Force editor validation. Deployment requires separate authorization.
