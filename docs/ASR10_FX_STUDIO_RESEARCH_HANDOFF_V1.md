# ASR-10 FX Studio research handoff v1

The companion `ASR10_FX_STUDIO_RESEARCH_HANDOFF_V1.json` is the machine-readable interface between this research repository and `/home/gamer/TROLLfx-ASR10-FX-Studio`.

It contains the 50 factory effect descriptors from the Studio catalog snapshot, the 19 sparse legacy production mappings, the complete HALL DECAY 0–99/128-raw-state ordered write mapping, and evidence pointers for the original OS sweeps. It contains metadata and mapping evidence only; it does not copy ROM, firmware, microprograms, original project/checkpoint files, raw private captures, logs, or audio assets.

The companion [FxESP descriptor crosswalk](hall_interaction_recovery/HALL_FXESP_DESCRIPTOR_CROSSWALK_V1.json) documents the effect-file parameter structure fields and the observed `A3+8` selector/handler relationship for eight HALL controls plus ROOM DECAY. Its schema and extraction cautions are included; the source guide, RAM dump, logs, and audio remain local and are identified by hashes only.

## Consumer rules

- Treat the Studio `catalog/effects.json` as the authoritative effect catalog. Compare its SHA-256 to `target_project.catalog_sha256`; embedded descriptors are a handoff-time snapshot.
- Assign Studio-owned effect-qualified parameter IDs. The legacy VST indices/IDs are provenance only.
- A captured parameter is not automatically production-ready. Preserve variation, startup/live phase, direction, duplicate states, register ordering and queued-versus-applied status. Do not interpolate or infer missing writes.
- `production_parameter_mappings` contains 19 old-plugin sparse mappings; it is not a claim of 19 full-range verified controls.
- Only HALL DECAY is reported as production/full-range and physically verified in this evidence snapshot. The original OS `0x5B` DECAY/LFD packed arithmetic is now recovered and cross-checked against captured transitions; the four associated coefficient writes and production integration remain unresolved. Diffusion has a QA-checked directional capture and a development prototype, but no production VST, persistence or Force verification. HFBW is captured but not integrated. HFD's full write group remains uncertain; only the old 31/32 endpoint path was production-tested. Detune and pre-delay register candidates remain heuristic.
- Private capture paths in JSON are pointers for authorized local research only. They are not files to copy into Studio or public packages.

## Current evidence levels

| Control | OS/register evidence | Production/physical status | Key limitation |
|---|---|---|---|
| HALL DECAY, variation 1 | Complete 100 display values, 128 raw states, direction-aware duplicates, ordered five-GPR group | Production audio/state path and Force 0–99 confirmed | Other HALL variations not covered |
| LOW FREQ DECAY, variation 1 | Full traversal and missing +5/down edge recovered; exact five-write group | Temporary research-runtime audio A/B only | Same five GPRs as DECAY; combined semantics unresolved |
| DIFFUSION, variation 1 | 198 in-domain directional edges, 28 direction-dependent states, ordered six-GPR group | Research prototype; one inherited native 78→79 audio comparison | No production persistence/Force validation; 0/up and 99/down unobserved |
| HI FREQ BANDWIDTH, variation 1 | Full two-span directional map, ordered 0x02 then 0x00 | Not integrated | Startup/live values differ at 86 |
| HI FREQ DAMPING, variation 1 | Full display/raw sweep | Old production route limited to 31/32 | Full write grouping and raw-state persistence unresolved |
| Detune rate/amount, pre-delay | Full variation 1 display captures; separate variation 2 rate capture | Not integrated | Register grouping/correlation still heuristic |

The JSON records exact source paths, commits, hashes, evidence pointers, and explicit uncertainty. Revalidate referenced file hashes when consuming a local evidence artifact.

## Snapshot identity

- Research integration branch: `research/asr10-hardware-functional-gap`
- Current integrated source head: `93851b0`
- Studio catalog SHA-256 at original handoff: `d28305bb0a23e10daecdf33a0f61423c06c5c44533d15b8ad4aa11536f8faf5c`

## Original-OS reference compiler increment

The research branch now includes a conservative evidence compiler at `tools/original_os_reference/compile_os_reference_trace.py` (commit `afeded6e65d50b6121d82763b79ef421ea24b1c6`). It consumes private outputs from the existing discovery-v2 display-driven runner, preserves ordered writes with PC/cycle/frame, separates idle baselines, and labels broad/conflicting windows. It never declares a mapping verified. Its focused `unittest` suite passes 4/4. The matching schema, run example hashes, and unsupported capabilities are recorded in the JSON.

## Original OS calculation trace and ES5510 pipeline update (2026-11-27)

Machine-readable handoff SHA-256: `65bd398101be54991968bbdc586104aea8dc1bd7cd7981c482dfbbb24d5f35ec`.

HALL Variation 1's original OS 3.53 callback for the GPR `0x5B` DECAY/LFD packed value is now decoded. Dispatcher `0x71C2` reads selector byte 5 from the operation stream at `A3+8`; table `0xFFFF8048 + 0x14` resolves to callback `0xFFF97922`. The callback treats DECAY as unsigned `d` and LFD as signed 8-bit `r`, computes `t=r+d`, clamps `t` to `[0,127]`, then subtracts `d`. The 24-bit write is `((q & 0xff)<<16) | low`, where `q=clamp(t,0,127)-d`; `low=0` only for `t<0` (the `MOVEQ` lower-clamp branch clears the saved DECAY byte), otherwise `low=d`. There is no scale/multiply in this routine.

The independent trace validator matches 385/385 completed LFD edit windows (251 distinct LFD raw bytes) at fixed DECAY raw `0x34` and 197/197 completed DECAY windows spanning raw `0..127` at fixed LFD raw `0x08`; zero formula mismatches or missing `0x5B` writes. The LFD capture's terminal restore is incomplete and these observations do not constitute all 256 possible LFD raw bytes. A six-run low/mid/high display grid shows final ordered write groups converge across DECAY-first and LFD-first host edit sequences, but a matched-checkpoint CPU-trace comparison remains outstanding.

GPRs `0x6E/0x03/0x04/0x05` are re-emitted unchanged by LFD-only adjacent edits and vary with DECAY; current instrumentation cannot distinguish recomputation from cache refresh. The ES5510 cross-reference confirms GPR `0x02` is an implicit per-PC delay-memory address offset at PC `0x02` (RAM mode `101b`), not an unused ALU operand. Full 89-slot timing review finds PC02's read reaches DIL at PC04, which does not consume DIL; PC03 replaces it before any later DIL consumer. No consumer of the PC02 result is found in the schedule. A new BANDWIDTH 50→51 OS trace confirms selector `0x0A` writes GPR `0x02=0x410000` and `0x00=0x3EFFFF`; GPR0 also has explicit HALL microprogram consumers. Direct ESPRAM address/data confirmation and audible role remain open.

HFD now has a complete OS-captured 0x6C/0x6D register-pair map for ROM-01 Variation 1: 128 pair states cover all 100 display values, with 28 direction-sensitive duplicate displays. Independent QA confirms `0x6D = q<<16` and `0x6C = 0x7FFFFF-(q<<16)` for every captured pair state. A matched 31→32 dispatch directly observes selector `0x0A` at `0xFFF97A2C` writing `0x6D=0x280000` then `0x6C=0x57FFFF`; the visible handler calls helper routines outside the imported payload, so arithmetic beyond the full captured pair relation is not claimed. Selector `0x02` separately emits 0x7C/0x7D, whose DSP role remains unknown. This does not claim production integration, audio fidelity, other variations, or the complete HFD callback write set.

Existing-trace descriptors also identify candidate HALL Variation 1 vector targets: DETUNE RATE selector 0x0B→0xFFF97A4E/GPR 0x6A; DETUNE AMT 0x0C→0xFFF97A66/GPR 0x68; PRE-DELAY 0x07→0xFFF979CC/GPRs 0x01/0x08. Captures correlate their candidate GPRs across 198/200, 198/200, and 1000/1002 steps, respectively, but handler invocations, exact write groups, transforms and audio semantics are not verified.

Matched one-edit/no-edit dispatch traces now establish operation selectors and ordered writes for HFD 31→32 (`0x0A`, 6D/6C pair), DIFFUSION 50→51 (`0x06`, six-GPR group), and BANDWIDTH 50→51 (`0x0A`, 02/00 pair). Independent QA confirmed both matched controls, dispatch selectors/table targets and ordered writes against the hash-bound logs. These are bounded OS traces; no diffusion/bandwidth formula or audio semantics is inferred. Existing range captures were reused: HFD covers all pair states/displays; DIFFUSION has 0–99 directional coverage; BANDWIDTH has a two-span 0–99 map with exact display-50 overlap and 28 direction-dependent displays; full-map QA remains pending. The specific newer lower-span source cited by the dispatch capture reaches 87, but does not invalidate the prior upper-span evidence. A tracked artifact cross-references 21 HALL GPRs against the full 89-slot schedule, including ALU/MAC consumers, implicit RAM offsets, RAM controls and pipeline timing. No LFD, HFD, DIFFUSION or BANDWIDTH production integration is claimed. See the machine-readable `original_firmware_parameter_engine`, `es5510_pipeline_cross_reference`, and `hall_joint_interaction_validation` sections for source commits, hashes, cases and limitations.
