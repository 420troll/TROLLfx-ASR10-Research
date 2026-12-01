# PC Batch 05 — V0.1 listening candidates

Source pin: d71d0703c1e44d256af86a121d64f9a6daa57e72. Branch chatgpt/pc-batch-05. Build in a separate directory with existing validated private factory asset root containing provider-index.tsv and Windows runtime asset root. Preserve all previously installed bundles.

Configure ASR10_PC_BATCH05=ON; BATCH05_FACTORY_ASSET_ROOT=<existing assets>; BATCH05_RUNTIME_ASSET_ROOT=<Windows-visible assets>. Disable other optional batches as usual. Build Release aggregate TrollfxASR10PCBatch05; install only individual targets TrollfxASR10Rom09V01, TrollfxASR10Rom26V01, TrollfxASR10Rom37V01, TrollfxASR10Rom38V01, TrollfxASR10Rom39V01, TrollfxASR10Rom40V01, TrollfxASR10Rom41V01. Report exact errors or install paths per ROM; no mapping redesign or firmware research. Existing assets are private.

| ROM | Mapped controls |
|---|---:|
| 09 | 9 |
| 26 | 13 |
| 37 | 10 |
| 38 | 8 |
| 39 | 13 |
| 40 | 15 |
| 41 | 10 |

Static checks: 78 control definitions, 28 preset arrays, 145 anchor cases, 220 ordered anchor words, reciprocal coupled peer IDs, ranges and defaults. Source 6a4542b, d44b405, identity a7a7ca4, CMake d71d070, bounded encoder capacity eight 3ad2ebd. Original DSP programs reused. Actual compiler/runtime/audio tests not run. No claim of complete firmware accuracy.

Known limitations: ROM09 host rotor state machine, fast/slow/inertia/switch not yet implemented; static factory-speed playback candidate only. ROM26 missing B1, right input switch/level, bass FC and trim; ROM37 missing B1 and L/R phase; ROM38 stereo spread omitted, eight oscillator rates use a provisional shared-table shape with exact observed anchors at 5/6. ROM39/40/41 pitch/volume/pan full ranges use provisional coupled formulas and exact nonconflicting captured anchors; raw ambiguity and coefficient scaling remain open. ROM40 delay feedback uses direct signed display scaling candidate. Delay address offsets match observed anchors but physical memory bounds and full-domain behavior unverified. Bus routing uses existing split frontend. Variations update mapped display controls only; no claim unmapped settings are restored. Quality writes six and chorus eight, same-frame group. User listening tests first, preserve V0.1 when approved. Start with conservative monitor volume.

Research continues on modulation and pitch, rotor host loop, filter controls for Batch04 V0.2, and Batch06. No need to wait on research for compilation.
