# PC Batch 04 — V0.1 Windows listening candidates

Branch chatgpt/pc-batch-04. Source pin 4d7ca8a1c26f3a2e7eb9cf098f040c8ffb957ace. Preserve all previously installed/approved binaries and Batch 03. Separate build directory. Use existing private validated asset root and working Windows VST3 toolchain.

| ROM | Effect | Native mapped controls |
|---|---|---:|
| 28 | GUITAR AMP1 | 19 |
| 29 | GUITAR AMP2 | 19 |
| 30 | GUITAR AMP3 | 19 |
| 43 | EXPANDER | 10 |
| 44 | KEYED EXPNDR | 12 |
| 45 | INVRS EXPNDR | 8 |
| 46 | DE-ESSER | 18 |
| 47 | DUCKER | 16 |
| 48 | RUMBLE FILTR | 4 |
| 49 | PARAM EQ | 10 |

Configure ASR10_PC_BATCH04=ON, BATCH04_FACTORY_ASSET_ROOT=<existing local validated root with provider-index.tsv>, BATCH04_RUNTIME_ASSET_ROOT=<asset root visible to Windows host>. Disable other opt-in ROM/batch targets and optional post-build validator as in earlier builds. Build aggregate TrollfxASR10PCBatch04 in Release; individual targets TrollfxASR10Rom28V01, TrollfxASR10Rom29V01, TrollfxASR10Rom30V01, TrollfxASR10Rom43V01, TrollfxASR10Rom44V01, TrollfxASR10Rom45V01, TrollfxASR10Rom46V01, TrollfxASR10Rom47V01, TrollfxASR10Rom48V01, TrollfxASR10Rom49V01. Install only these ten uniquely identified bundles in established Ableton VST3 directory. If aggregate configuration/build fails, report exact diagnostics; continue other targets where feasible without redesign. Report source SHA, build/install outcomes and paths per ROM, basic load smoke test if readily available. Do not publish proprietary assets, modify mapping algorithms, or undertake firmware research.

Shared frontend reused with Batch04-only 100% wet default and 35 discrete ratio labels; no meters or custom UI. Guitar candidates distribute input across validated serial input ports; dynamics/EQ/filter use factory input only, no unverified external key inputs. User listening: compare bypass and wet playback; test gain/threshold, attack/release, ratio where exposed, EQ frequency/gain/Q, filter behavior and four variations. Start monitoring at a conservative playback level.

Static checks passed: 135 distinct native definitions, 40 variation arrays, 258 captured anchor cases and 385 checked register words. Shared Q table 18/18 entries, 34 Q observations, direct mid EQ interpolation 34/34 exact, bass 20/20 exact, treble 24/24 exact (408a2b3, fbcb24c, 4d7ca8a), 70 dynamics observations reproduced. Source commits d80a0fb (mappings), 8685850 (identity), 88c8591 (frontend), c2ed1df (CMake), 9591c90 (mid EQ). Compilation, installation, runtime audio and full parameter-domain numerical equivalence remain unverified.

Known omissions/limits: guitar low-pass is an eight-write family (current encoder capacity five); retain its initialized coefficients pending original tables and a bounded extension of write capacity. Guitar/rumble BUS1, ROM43/44 expansion ratio, ROM43/48 low-pass, ROM45 gate/trim, ROM46 high-pass, ROM47 ratio/gate-off/high-pass/trim, ROM49 trim are not mapped in this preview. ROM46 bass frequency uses a provisional shared destination. Guitar PRE-EQ trim and shared transfer functions at unobserved points remain provisional. Keyed expander/ducker have no validated external sidechain path. Factory variations apply mapped display defaults; unmapped settings remain initialized rather than complete original variation states. No claim of original 0 dB saturation behavior, full filter endpoints or exact routing. Preserve previous releases; later fixes use separate versions.

Research continues independently into remaining guitar filters, detector routing, EQ tables and Batch 05. User does listening tests; no extended desktop verification gate.
