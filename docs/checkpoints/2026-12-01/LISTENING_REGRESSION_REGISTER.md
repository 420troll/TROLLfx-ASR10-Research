# Listening regression register — 2026-12-01 Pacific

Preserve accepted standalone releases; source migration must not redesign working DSP.

| Priority | Issue | Baseline / required action |
|---|---|---|
| P0 | Hall LF decay and decay interaction; earlier tail died too soon | Corrected listening-approved Hall commit fd23c361e73cc690496f6aea960bdcd9f9568bda; preserve coupled arithmetic, initialization, mapping and output. Do not generalize to other ROMs without evidence. |
| P0 | ROM07 phaser weak/inaudible, width/feedback uncertain, missing depth, rate separated | Standalone 6c68d8497d01b8f4a21bc8de540223125d087153 vs consolidated 49462a937e769217226ef38016501bcc83fca2a6; compare program, rate, serial lanes, initial GPR/DRAM, ordered writes and consumer. Depth candidate not verified. |
| P0 | Flanger sounds delay-like; controls uncertain | ROM08/37 inspect routing, modulation state, rate/width/center/feedback; exact rate table alone does not establish audible response. |
| P1 | ROM07 LF decay/reverb tail and subtle detune | Isolate full coupled raw state; compare Hall only as reference, not presumed identical handler. |
| P1 | ROM25 reversed pan, bus mix, zero-time echo | Preserve accepted standalone 8652c892510fe5cac6f2867298eb61ba78bc65c7; regression check. |
| Regression only | ROM35 E Time L/R and highest rate previously uncertain | User retested ROM35 on 2026-12-01 and explicitly passed sound; no corrective DSP work requested. Preserve accepted standalone e0e6befd5549ff541a669ff3507ad6972b130508; exact retested build not identified. Historical control-specific uncertainty is not a current failure. |
| P1 | ROM04 earlier right delay limited, feedback/mix failed | V0.7 hardware-approved 420troll/TROLLfx-5510-FX a0466e9699d5bd49c37084df0d8fb1b05d296cc6; route input0/output1, GPR 0b/0c/06/7c. |
| P1 | ROM42 dynamics and presets | Preserve accepted 16aee6bbc5e6a0b89964602d93b93a302fe9d5dc. |
| P1 | ROM10 variation slider notification | Preserve corrected host notification and accepted Force V0.5.1. |
| P1 | Batch05 Ableton scanning hang | Final resolution not established; isolated load checks before batch install. |
| P2 | UI labels too large, missing/split controls | Full descriptive names, logical processing groups, stable IDs, generated UI; verify UI vs host automation dispatch. Q-Link deferred. |

Completed research: checkpoint 3644f77 (ROM02 names and all 128 sine words), 866c5c8 (ROM40 direct signed regeneration). Named variation inventory is not certification of hidden factory states. Keep distinct research/production/listening status.

Next development: preserve corrected Hall source; integrate completed numerical families; compare ROM07 standalone/consolidated; migrate controllers without changing audible behavior. No broad desktop gate or two-point restrictions. Report provisional mappings honestly.

## Late-session validation — December 1 Pacific

- ROM04 portable candidate, source `17a61b8c6220870331bd24adc62bc08ceb66361b` on `chatgpt/portable-parity-rom04-v1`: Build Codex reports successful portable compilation, focused test 1/1, JUCE VST3 target `TrollfxAsr10Rom04Portable_VST3` build exit 0. Installed distinct `TROLLfx ASR-10 ROM04 DUAL DELAYS Portable.vst3` in per-user Common/VST3; 59→60 bundles; installed binary hash matches artifact (digest not supplied). Five controls, internal DSP Mix, routing and factory rate retained; no second crossfade; no Force deployment. Nonfatal fopen/temp-directory warnings and unavailable pwsh.exe; moduleinfo.json generated. Windows build/installation passed, user listening and formal automatic definition registration still pending. Hardware-approved T8R7 remains protected.
- ROM35: user explicitly reports sound was good and gives a pass. Do not reopen as a corrective task without a new reproducible symptom. Exact installed version/commit not stated; do not infer it or claim every parameter or firmware mapping is certified. Keep historical uncertainty as research-only context.
- Coverage: 3/50 portable controller source candidates; third now compiled and installed, not listening-approved or fully registered in common generated-definition pipeline. Retain original formal 2/50 metric separately until registry integration is done.
