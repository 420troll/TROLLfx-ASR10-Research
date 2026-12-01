# Final combined PC production batch — 13 ROMs

User direction (2026-12-01): merge original Batch 06 and Batch 07 into one final release and one Build Codex installation handoff. Existing Batch05 remains independent and available for compilation. Do not replace approved binaries or delay production for listening tests.

Branch: chatgpt/pc-batch-06. Parent Batch05 handoff 351aa81. Combined final batch supersedes the six-slot checkpoint and the separate Batch07 plan.

| ROM | Original program | Transaction records | Distinct isolated observations | Variation sets in inventory |
|---|---|---:|---:|---:|
| 01 | HALL REVERB | 0 | 0 | 4 |
| 02 | 44KHZ REVERB | 26 | 20 | 0 |
| 03 | ROOM REVERB | 78 | 40 | 4 |
| 04 | DUAL DELAYS | 16 | 15 | 4 |
| 05 | 44KHZ DELAYS | 16 | 15 | 4 |
| 11 | CMP+DIST+REV | 26 | 21 | 4 |
| 12 | DIST+CHO+REV | 38 | 34 | 4 |
| 13 | WAH+DIST+REV | 24 | 21 | 4 |
| 17 | SMALL PLATE | 44 | 25 | 4 |
| 27 | VCF+DISTORT | 32 | 24 | 4 |
| 31 | SPKR CABINET | 10 | 2 | 4 |
| 32 | TUNABLE SPKR | 30 | 22 | 4 |
| 50 | VAN DER POL | 12 | 4 | 4 |
| Total | 13 ROMs | 352 | 243 | 48 |

Evidence: CHATGPT_PC_BATCH06_ISOLATED_AUDIT.json (9070002) and CHATGPT_PC_FINAL_SEVEN_AUDIT.json (1e41ad9), research baseline 496c0dc. Missing ROM01 transaction file is not evidence that HALL has no research: reuse existing es5510_hall_decay_control.hpp and es5510_hall_v02_maps.hpp; confirm register bindings and integrate prior hardware-approved control implementation rather than re-derive it. ROM02 has no captured variation-default inventory in this source; do not label invented presets as factory. ROM03 reports 60 active words and 44.1 kHz; ROM02 and ROM05 observed timing slopes are 44 words/ms despite catalog metadata indicating 89 words/29.761895 kHz. Resolve actual validated package program length, reference rate and time mapping from provider-index and private manifests before release. No global sample-rate/89-word assertion for this batch.

Implementation priority: reuse validated original programs; prior Hall, Room, Small Plate and Dual Delays controls; shared EQ/gain and filter families; one-bus delay insert with independent L/R, mix and feedback per user preference. Separate repeated background modulation writes from static changes for ROM12/13. ROM31 output gain is the only isolated native control; recover bus/variation differences before claiming full cabinet presets. Preserve raw coupled controls. Use bounded ordered groups of up to eight with existing common controller. No arbitrary guessed destinations, no new generic filter topology replacing original programs.

Final planned aggregate: ASR10_PC_BATCH06=ON, TrollfxASR10PCBatch06, thirteen unique individual VST3 targets for slots 01,02,03,04,05,11,12,13,17,27,31,32,50. Use a separate build directory and existing validated private assets. One pinned PC_BATCH06_HANDOFF.md when the source is ready; no separate Batch07 install. Individual definitions and aggregate build integration are not yet complete. No compilation/install claim at this checkpoint.

All-50 coverage plan: 37 prior source candidates + 13 final candidates = 50 unique slots. Prior source coverage does not establish actual compiled or listening-approved counts. Batch04 missing filter controls and Batch05 refinements are separate follow-up versions, not prerequisites to final batch development.
