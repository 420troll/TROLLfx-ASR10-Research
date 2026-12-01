# ASR-10 — All-50 firmware calculation research and production scale-up

This is a standing extension of the existing research assignment, not a restart. Continue active local work; do not repeat previous captures.

Read docs/PC_BATCH02_FIRMWARE_ACCURACY_REQUEST.md at 626e9ed and standing workflow at 8d9d43e. Latest confirmed research baseline 7e584ef on research/all-rom-firmware-evidence. The direct table dump has three regions of 256 entries; physical dump length does not establish legal control ranges.

## Objective
Enable ChatGPT to produce increasingly large batches of original ES5510 effects by recovering shared original OS 3.53 calculation families and per-ROM operation bindings. Preserve all approved effects. Research proceeds independently of listening tests and does not edit plugin production source.

## Immediate priorities
- Complete decay display/raw tables, LF-decay retention and coupled arithmetic, detune-depth instructions, reverse envelope and threshold index conversions. Confirm legal boundaries and coefficient expansion of the three existing direct reads; do not dump them again. Detune candidate indices 0..99 are contiguous and increasing, but the actual legal indices need confirmation; a break occurs at 131. Reverse envelope indices 0..62 appear to be one timing sequence; existing four coefficients correspond to indices 10,11,26,27. Threshold matches 0x00b5 and 0x00cb at physical offsets 211 and 212; establish base/index semantics rather than assuming all 256 entries are threshold data.
- Extend shared evidence across ROM14–24, then dynamics ROM42–47, EQ/filter ROM33–36/42/46–49, modulation/pitch ROM09/37–41, distortion/guitar ROM11–13/27–32; cover remaining slots using the same process.
- Prioritize shared conversion tables, selector handlers and operation-stream bindings that unlock the most distinct unapproved effects. Locate effect-specific exceptions and signedness, rounding, saturation, memory bounds, coupling and variation dependencies. Inspect actual serial directions and signal consumers; distinguish audio from detector/key inputs.
- Where available, publish the full factory variation raw defaults and ordered initialization deltas; preserve distinction from observed LCD defaults. Do not duplicate existing datasets.

## Deliverables
Maintain compact machine-readable evidence with reusable family IDs and a per-ROM binding index. Each family should specify table address, entry width/stride, legal raw range, display-to-raw and inverse conversion or measured anchors, coefficient expansion and ordered write semantics, evidence/provenance, and unresolved fields. Each binding should identify ROM, variation applicability, control, selector/descriptor, family ID, target register(s), coupled operands, first DSP consumers, and coverage status. Reuse existing schemas/files where practical rather than building a new framework. Include enough information for ChatGPT to implement without another local probe. Keep original firmware and private raw captures local; export derived numerical evidence.

For each incremental commit, report the families and ROMs newly unlocked, exact numerical coverage, exceptions, and remaining blockers. When blocked, move to the next high-yield family. No repeated broad sweeps or narrative-only reports. Targeted local probes only where existing captures/direct extraction cannot answer the question.

## Production division
ChatGPT handles independent mathematical analysis, C++ implementation, shared frontend/engine integration, GitHub publication, and batch handoffs. Research Codex supplies local firmware evidence. Build Codex compiles and installs one aggregate target per batch; user listens and decides acceptance. Batch 02 is five reverbs; subsequent targets are approximately 6, then 8–10 where supported, excluding approved effects and avoiding forced grouping across incompatible architectures. No complete research coverage gate for listening previews. No claims of verified full-domain equivalence without evidence.
