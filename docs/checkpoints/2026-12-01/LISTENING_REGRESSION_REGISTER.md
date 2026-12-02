# Listening regression register — 2026-12-01 Pacific

Preserve accepted standalone releases; source migration must not redesign working DSP.

| Priority | Issue | Baseline / required action |
|---|---|---|
| P0 | Hall LF decay and decay interaction; earlier tail died too soon | Corrected listening-approved Hall commit fd23c361e73cc690496f6aea960bdcd9f9568bda; preserve coupled arithmetic, initialization, mapping and output. Do not generalize to other ROMs without evidence. |
| P0 | ROM07 phaser weak/inaudible, width/feedback uncertain, missing depth, rate separated | Standalone 6c68d8497d01b8f4a21bc8de540223125d087153 vs consolidated 49462a937e769217226ef38016501bcc83fca2a6; compare program, rate, serial lanes, initial GPR/DRAM, ordered writes and consumer. Depth candidate not verified. |
| P0 | Flanger sounds delay-like; controls uncertain | ROM08/37 inspect routing, modulation state, rate/width/center/feedback; exact rate table alone does not establish audible response. |
| P1 | ROM07 LF decay/reverb tail and subtle detune | Isolate full coupled raw state; compare Hall only as reference, not presumed identical handler. |
| P1 | ROM25 reversed pan, bus mix, zero-time echo | Preserve accepted standalone 8652c892510fe5cac6f2867298eb61ba78bc65c7; regression check. |
| P1 | ROM35 E Time L/R and highest rate uncertain | Preserve accepted e0e6befd5549ff541a669ff3507ad6972b130508, isolate uncertain controls. |
| P1 | ROM04 earlier right delay limited, feedback/mix failed | V0.7 hardware-approved 420troll/TROLLfx-5510-FX a0466e9699d5bd49c37084df0d8fb1b05d296cc6; route input0/output1, GPR 0b/0c/06/7c. |
| P1 | ROM42 dynamics and presets | Preserve accepted 16aee6bbc5e6a0b89964602d93b93a302fe9d5dc. |
| P1 | ROM10 variation slider notification | Preserve corrected host notification and accepted Force V0.5.1. |
| P1 | Batch05 Ableton scanning hang | Final resolution not established; isolated load checks before batch install. |
| P2 | UI labels too large, missing/split controls | Full descriptive names, logical processing groups, stable IDs, generated UI; verify UI vs host automation dispatch. Q-Link deferred. |

Completed research: checkpoint 3644f77 (ROM02 names and all 128 sine words), 866c5c8 (ROM40 direct signed regeneration). Named variation inventory is not certification of hidden factory states. Keep distinct research/production/listening status.

Next development: preserve corrected Hall source; integrate completed numerical families; compare ROM07 standalone/consolidated; migrate controllers without changing audible behavior. No broad desktop gate or two-point restrictions. Report provisional mappings honestly.