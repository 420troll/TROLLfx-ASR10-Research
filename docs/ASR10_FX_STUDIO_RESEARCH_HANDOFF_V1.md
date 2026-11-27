# ASR-10 FX Studio research handoff v1

The companion `ASR10_FX_STUDIO_RESEARCH_HANDOFF_V1.json` is the machine-readable interface between this research repository and `/home/gamer/TROLLfx-ASR10-FX-Studio`.

It contains the 50 factory effect descriptors from the Studio catalog snapshot, the 19 sparse legacy production mappings, the complete HALL DECAY 0–99/128-raw-state ordered write mapping, and evidence pointers for the original OS sweeps. It contains metadata and mapping evidence only; it does not copy ROM, firmware, microprograms, original project/checkpoint files, raw private captures, logs, or audio assets.

## Consumer rules

- Treat the Studio `catalog/effects.json` as the authoritative effect catalog. Compare its SHA-256 to `target_project.catalog_sha256`; embedded descriptors are a handoff-time snapshot.
- Assign Studio-owned effect-qualified parameter IDs. The legacy VST indices/IDs are provenance only.
- A captured parameter is not automatically production-ready. Preserve variation, startup/live phase, direction, duplicate states, register ordering and queued-versus-applied status. Do not interpolate or infer missing writes.
- `production_parameter_mappings` contains 19 old-plugin sparse mappings; it is not a claim of 19 full-range verified controls.
- Only HALL DECAY is reported as production/full-range and physically verified in this evidence snapshot. LFD's missing +5/down edge is now captured, but integration remains blocked by overlap with all five DECAY GPRs and unresolved combined semantics. Diffusion has a QA-checked directional capture and a development prototype, but no production VST, persistence or Force verification. HFBW is captured but not integrated. HFD's full write group remains uncertain; only the old 31/32 endpoint path was production-tested. Detune and pre-delay register candidates remain heuristic.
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

- Research handoff commit: `897b96f8668242ee303b91dbc43de80a51ddcd9e`
- JSON SHA-256: `1cc8a8e4df25e83aa3a436778c214b90025e11612ccd2b01367d3c06b5c73262`
- Studio catalog SHA-256 at handoff: `d28305bb0a23e10daecdf33a0f61423c06c5c44533d15b8ad4aa11536f8faf5c`

## Original-OS reference compiler increment

The research branch now includes a conservative evidence compiler at `tools/original_os_reference/compile_os_reference_trace.py` (commit `afeded6e65d50b6121d82763b79ef421ea24b1c6`). It consumes private outputs from the existing discovery-v2 display-driven runner, preserves ordered writes with PC/cycle/frame, separates idle baselines, and labels broad/conflicting windows. It never declares a mapping verified. Its focused `unittest` suite passes 4/4. The matching schema, run example hashes, and unsupported capabilities are recorded in the JSON. The current JSON SHA-256 is `8338f1325ca4e7e50763cdc2645c684fb1729259b1eb34e72613495f659f5e73`.
