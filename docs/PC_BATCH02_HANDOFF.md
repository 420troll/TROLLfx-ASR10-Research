# PC Batch 02 — V0.1 build and listening handoff

Branch chatgpt/pc-batch-02. Production source pin 0a0c69a45c6e874bfe38fa105e62a46141a4758f. Base is approved ROM25 V0.3 at 8652c892510fe5cac6f2867298eb61ba78bc65c7. Do not rebuild, uninstall or overwrite approved plugins.

| ROM | Effect | Mapped native controls |
|---|---|---:|
| 14 | SMALL ROOM | 22 |
| 15 | LARGE ROOM | 22 |
| 16 | HALL REVERB2 | 22 |
| 18 | LARGE PLATE | 14 |
| 19 | REVRSE REVRB | 10 |

Five individual VST3s; 90 mapped native controls total, 20 variation display-default sets, plus shared host controls. Original ES5510 programs and common Batch 01 host frontend, split stereo input architecture inherited from ROM25 (provisional per-ROM audio port selection). Unique VST3 identities. Source includes direct detune table coefficients at indices 0..99 from research 7e584ef, matches four observed raw/display anchors; full index conversion remains provisional.

## Build Codex only
Use existing working Windows VST3 build toolchain and existing private validated asset root (provider-index.tsv); do not obtain or publish firmware. Configure a separate Batch02 build directory, existing SDK options, ASR10_PC_BATCH02=ON, BATCH02_FACTORY_ASSET_ROOT=<local validated asset root>, BATCH02_RUNTIME_ASSET_ROOT=<same asset root as visible to Windows host>. Disable other optional batch/ROM targets. Build aggregate TrollfxASR10PCBatch02 in Release; individual targets TrollfxASR10Rom14V01, TrollfxASR10Rom15V01, TrollfxASR10Rom16V01, TrollfxASR10Rom18V01, TrollfxASR10Rom19V01. Install only these five bundles into the established Ableton VST3 folder. Report source SHA, exact paths, each build/install outcome, any compiler or asset errors. Basic load/smoke test if readily available; no extended desktop validation gate. Do not redesign mappings or undertake research. If compilation fails, provide exact diagnostics and stop affected target, continue independent targets if possible.

## User listening
Check stereo playback, wet/dry and bypass, decay and pre-delay, damping, detune rate/depth (rooms/hall), reflection levels and times, plate balance, reverse envelope/trigger, and four variations per effect. Report pass/fail per effect and problematic controls; no need to test every setting. Do not overwrite approved binaries.

## Known limitations
Source static checks: 90 distinct mappings, 20 preset arrays, 56 timing observations across 20 consistent groups; actual compilation, load and listening not yet verified. Decay display/index and coupled LF arithmetic, depth, envelope timing and trigger conversion, selected routing and other unverified ranges remain provisional. ROM19 diffusion destinations not mapped; BUS1 destination provisional. Do not claim full original-firmware numerical equivalence. Research continues in parallel; no need to wait for complete coverage. ChatGPT owns production changes and subsequent batch development.
