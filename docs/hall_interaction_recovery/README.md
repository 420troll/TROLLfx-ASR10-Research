# HALL joint parameter interaction evidence

## Descriptor inventory

`HALL_VARIATION1_DESCRIPTOR_INVENTORY_V1.json` records the eight manual-listed
HALL Variation 1 descriptors from the existing OS RAM snapshot: descriptor
address and bytes, resolved label pointer, type, VAR-relative storage offset
and captured raw value, `FxESP` bytes, and observed selector/handler/write
group. `tools/validate_hall_variation1_descriptors.py` checks the inventory
against the hash-bound local RAM image and manual-derived catalog. The evidence
does not decode all `FxESP` operands or claim coefficient formulas.

## DIFFUSION raw-to-register reference

`HALL_DIFFUSION_SELECTOR06_DIRECT_MAP_V1.json` contains the 128 raw-byte output
groups from direct execution of the hash-pinned original 68000 selector-06
wrapper/helper. The map is keyed by raw byte only. The direction-sensitive
display/raw observations remain separate in
`HALL_DIFFUSION_DIRECTIONAL_DISPLAY_RAW_V1.json`. All 198 existing Variation 1
panel-transition register rows were compared to the direct results; 198 matched
across all 128 raw states. Later 0x7C/0x7D writes in the same coarse trace group
are excluded from the immediate six-write result. This establishes CPU handler
output and agreement with existing OS trace writes, not standalone ES5510/audio
or Ensoniq-fidelity equivalence. Reproduce with
`python3 tools/hall_diffusion_direct_map.py --write`; validate the committed
artifact with `python3 tools/hall_diffusion_direct_map.py`.

## HALL LOW FREQ DECAY signed display conversion

`HALL_LFD_SIGNED_DISPLAY_CONVERTER_V1.json` and `tools/hall_lfd_reference.py` now recover the OS display conversion from captured instruction execution and the local verified OS 3.53 ROM table. `0x004A2C` emits the sign and takes the byte magnitude; `0x004A4A` indexes the 129-byte lookup table at `0xFFF825A9`. All 386 existing directional transitions and four separately recorded path starts match this conversion. The duplicate `+8` arrivals (`0x0A`/`0x0B`) and `-4` arrivals (`0xFA`/`0xFB`) are explained by lookup collisions; the editor stepper itself remains stateful. The original ROM payload and raw traces remain local. Focused validation: `python3 tools/hall_lfd_reference.py --validate-observations --validate-captures`.

This resolves the previous signed display-converter gap documented in `HALL_LFD_SIGNED_STEPPER_FORMATTER_GAP_V1.json`. It does not resolve joint DECAY/LFD DSP coefficient calculation or establish behavior outside HALL Variation 1.

The companion JSON records three short, deterministic ASR-10 OS 3.53 interaction probes. The probes answer a narrow question that separate one-parameter sweeps cannot: whether DECAY TIME and LOW FREQ DECAY independently write their overlapping GPRs.

## Finding: DECAY and LFD share a joint five-register block

The captured register order is `0x6E, 0x5B, 0x03, 0x04, 0x05`.

At DECAY display 40→41 with LFD held at +6, OS writes:

`0x6E=0x350000, 0x5B=0x080035, 0x03=0x350000, 0x04=0xCB0000, 0x05=0x6A0DFF`

Holding LFD at +5 gives the same four other values, but `0x5B=0x070035`. At DECAY 41, changing LFD +5→+4 changes `0x5B` to `0x060035`, while the other four register values remain the same; restoring +4→+5 restores `0x5B=0x070035`.

This small grid supports a separable joint state: the DECAY raw state is reflected in the lower byte of 0x5B and in 0x6E/0x03/0x04/0x05; the LFD state contributes the upper byte of 0x5B. The OS nevertheless emits the same ordered five-register group for either edit. This is enough to reject two independent complete lookup tables that overwrite each other. It does **not** recover the full joint function, all display/raw duplicates, all directions, all variations, or a production implementation formula.

The first LFD edit in a fresh editor session is a broad 516-write burst. It stays unassigned. Subsequent reversible transitions produce the exact five-write group. The report preserves both the burst and the repeatable groups by raw-log hash.

## HFD extra-write reconciliation

The existing full HFD sweep reaches all legal values 0–99 and returns to 31. Its two uncaptured “step done” records are attempts to move outward from 99 and 0; those are boundary no-ops, not missing in-domain transitions.

The extractor labels 19 windows as candidate HFD writes plus other writes. The first is the broad 513-write 31→32 edit/initialization burst. In the remaining 18 windows, the extras are only 0x7C/0x7D. A focused one-edit-then-idle capture recorded a 0x7C/0x7D sequence for about 0.458 seconds after one HFD 31→32 tap, with no further parameter edit. A matched fresh-boot control then compared the same 30.0–30.6 second window: the no-edit run had zero host writes and zero 0x7C/0x7D writes, while the single-edit run had 38 writes to 0x7C and 40 to 0x7D. The events ran from 30.072 to 30.530 seconds; the tap ended at 30.130 seconds. Their association with the HFD edit or a refresh induced by it is observed, but their DSP meaning remains unproven. Keep them as unattributed edit-associated writes, not noise or a verified HFD coefficient group.

The 0x6C/0x6D HFD candidate is still a frequency-derived grouping, not a recovered calculation routine. Keep the full range unpromoted until instruction-level correlation and repeatable exact target groups settle the 19-window issue. The endpoint no-op taps do not prevent mapping the legal display range.

## Existing detune and pre-delay evidence

Variation 1 captures exist for DETUNE AMT 0–99, DETUNE RATE 0–99, and PRE-DELAY TIME 0–500 ms. The extracted candidates are respectively 0x68, 0x6A, and 0x01/0x08. Their extractor reports classify the group selection as a frequency heuristic; pre-delay also has 19 transitions with non-candidate writes. Do not turn those candidates into exact coefficient formulas without routine-level or controlled transaction evidence.

## Provenance and reproduction

Exact private log paths, hashes, harness hashes, CLI binary hash, ROM/OS paths, and helper commit are in `HALL_JOINT_PARAMETER_EVIDENCE_V1.json`. Private raw logs, ROMs, firmware, and audio are deliberately not copied to Git. The new interaction harness imported the committed display-driven probe helper from `research/asr10-automated-parameter-discovery-v2` (`e29cb8a`) and used the existing research CLI from `research/asr10-full-factory-parameter-recovery` (`64d893f`). New interaction captures used `ESP_HOSTLOG=1`, `ASR_ROUTE=-1,-1,1,-1,0`, and `ASR_TEST_SINE=440:0.25`.

The HFD sweep source map and v4 DECAY CPU trace are referenced in the JSON as prior evidence. These new interaction captures did not enable the 68000 instruction trace; firmware routine attribution remains the firmware-tracing agent’s task.

The caller-trace matched control used the same startup, selection, sine route, `ESP_HOSTLOG=1`, and `ESP_CALLER_TRACE=1`. Across the 30.0–30.6 second comparison window, the no-edit run produced zero host writes and zero GPR 0x7C/0x7D writes. The one-edit run produced 38 writes to 0x7C and 40 to 0x7D. Host writer PC: `0xFFF97792`. Caller PCs: `0xFFF97694` for all 0x7C writes; `0xFFF97694` (38), `0xFFF9743E` (1), and `0xFFF974FA` (1) for 0x7D. Events ran from 30.072 to 30.530 seconds, continuing after the panel edit completed at 30.130 seconds. Two CPU trace windows were captured at cycles 482266780 and 482274352, targeting GPR 0x6E; each contains 512 instruction samples and no near-A6 memory writes. These windows and caller PCs are evidence for follow-on firmware/Ghidra correlation, not semantic identification of 0x7C/0x7D.

The matched control establishes that this trace sequence is associated with the HFD edit or its induced refresh. It does not establish the sequence’s DSP meaning. The two caller PCs other than 0xFFF97694 and the instruction windows around 0x6E writes are preserved for firmware/Ghidra correlation. See the JSON for instruction PCs, exact windows, hashes, and private log paths.

## Follow-up DECAY/LFD order grid

A six-run, display-gated follow-up tested base DECAY displays 0, 50, and 99 with LFD +4→+5, once editing DECAY first and once editing LFD first. Each run used the same fresh-boot OS/ROM/variation selection procedure; all six selected ROM-01/Variation 1 and completed with no panel-action timeout. The exact panel states, cycles, ordered writes, private log paths, and hashes are in `HALL_JOINT_GRID_V2.json`.

For each tested base, both orders converged to the same final register group after both edits. The common final states were:

- DECAY 0→1 / LFD +4→+5: `0x6E=0x010000, 0x5B=0x070001, 0x03=0x0C0000, 0x04=0xF40000, 0x05=0x7EDFFF`.
- DECAY 50→51 / LFD +4→+5: `0x6E=0x410000, 0x5B=0x070041, 0x03=0x410000, 0x04=0xBF0000, 0x05=0x5EFDFF`.
- DECAY 99→98 / LFD +4→+5: `0x6E=0x7E0000, 0x5B=0x01007E, 0x03=0x4C0000, 0x04=0xB40000, 0x05=0x52DFFF`.

At bases 0 and 50, the LFD transition changes the upper portion of GPR 0x5B from 0x06 to 0x07 while the DECAY state occupies the low byte. Near DECAY 99, the intermediate LFD-first write at raw DECAY 0x7F is `0x5B=0x00007F`; after DECAY 99→98 it is `0x01007E`. In DECAY-first order, the LFD edit at DECAY 98 re-emits `0x01007E`, the same value already written by the DECAY transition. This high-end result is consistent with a quantized or interacting joint calculation, but does not establish which. Do not infer a general split-byte formula or extrapolate from these three points.

The existing DECAY transition matrix identifies the raw DECAY codes for displays 0, 50, and 99 as 0, 64, and 127 respectively. The six new host-write logs did not capture the OS's internal raw LFD variable; the emitted GPR payloads are DSP values and must not be mislabeled as that OS variable. The first setup edit from LFD +6→+5 also produced a broad 516-write burst in every fresh boot; it is retained but excluded from parameter-group attribution. The subsequent +5→+4 setup transition produced nine writes. Target edit transactions were five ordered writes each.

## HFD caller-PC correlation

`HFD_CALLER_PC_CORRELATION_V1.json` joins the matched no-edit/edit logs with existing OS 3.53 boot-ROM disassembly. The no-edit 30.0–30.6 second interval contains no host GPR writes; the single HFD 31→32 interval contains an edit-associated refresh. The 0x7C/0x7D events start at 30.072 seconds, while the actual panel tap runs 30.019–30.130 seconds.

The immediate host writer `0xFFF97792` is the generic host-port store helper. Caller `0xFFF97694` is the return address from that helper inside a generic host-exchange/status-read routine. The two less frequent callers are more informative: `0xFFF9743E` and `0xFFF974FA` fall inside the generic effect-record loader. The first site emits 11 setup/record values, including `0x6C=0x580000`, `0x6D=0x280000`, and `0x7D=0x7FFFFF`. The second site emits 99 values across the GPR initialization set, including `0x7D=0x7FFFFF`.

This establishes that the edit window includes an effect-record/GPR refresh, in addition to ordinary shared host-exchange writes. The 0x7D maximum value is present in that record upload. Later, 0x7C changes from zero to `0x3D0000`, resets to zero, then advances through a 38-write progression to `0x3D0000`; 0x7D is repeatedly `0x7FFF00`. No-edit absence plus the loader callsites favors an edit-triggered refresh over ambient traffic. The available caller PCs do **not** prove the later 0x7C progression is an HFD coefficient, identify the meaning of either GPR, or distinguish a computed value from a post-refresh ramp. Do not assign 0x7C/0x7D HFD semantics from these traces.

The decoded listing artifacts are private and remain outside Git. Their paths and hashes, along with the identical interleaved boot-ROM hash and the source trace hashes, are recorded in the JSON.

## GPR consumer and pipeline cross-reference

`HALL_GPR_PIPELINE_CROSS_REFERENCE_V1.json` condenses the decoded consumers for the HALL GPRs implicated by existing OS capture evidence. It separates explicit ALU/MAC operand use from the per-slot implicit `GPR[PC]` RAM offset, records the decoded RAM control and lists only capture-level parameter correlations. It adds no new emulator data and embeds no instruction words or private assets. The timing fields describe the decoder/simulator pipeline model; they do not establish musical semantics or coefficient formulas. HFD 0x7C/0x7D remain edit-associated but semantically unresolved.

## HFD operation-dispatch capture

`HFD_DISPATCH_TRACE_V1.json` preserves a matched no-edit versus HFD 31→32 trace with instruction snapshots at the OS operation dispatcher. It records the `(A3+8)` stream bytes, selector-table target, A6 RAM context, and ordered host GPR writes with cycles and caller PCs. The edit run reaches selector `0x0A` and emits `0x6D=0x280000`, then `0x6C=0x57FFFF`; the preceding effect-record upload had `0x6C=0x580000`, `0x6D=0x280000`. This is direct evidence for the observed edit-path write group and transition. Selector `0x02` emits the observed `0x7C/0x7D` pair, but its broader musical role remains unassigned. Raw logs/audio remain private and are hash-bound in the JSON.

`HALL_HFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json` records the existing 0–99 HFD display sweep as direction-specific OS-captured raw states. It contains all 128 distinct candidate GPR 0x6C/0x6D pairs and preserves the 28 display values that have different raw states in up and down captures. Across the captured 128 pairs, the state identity is `GPR6D=(raw_code<<16)` and `GPR6C=((0x7F-raw_code)<<16)|0xFFFF`; this is a compact identity of the captured pair table, not proof of production integration. The selector-0A dispatcher is separately observed in the matched 31→32 edit trace, but its runtime sample writes the display-31/raw-40 pair. Native captured-GPR audio replay covers example displays 0, 31, 32, 50, and 99, with repeated 31 bit-identical; it is not production VST validation. Focused checks: `python3 tests/test_hall_hfd_display_raw_evidence.py`.

`HALL_DIFFUSION_DISPLAY_RAW_PARTIAL_V1.json` records the only directly captured HALL DIFFUSION state-byte transition found in existing evidence: address `0x02A6EF` changes `0x40→0x41` during the panel edit `50→51`, before the LCD completion marker reports 51. The same run dispatches selector `0x06` and emits the six ordered writes listed in the artifact. The existing 198-step full-range sweep contains display events and GPR payloads, but no direct RAM events, so it cannot fill raw states for displays 0–49 or 52–99. The single matched capture is evidence for that transition only; do not infer any other display/raw pairs or coefficient formula from the GPR values. Focused check: `python3 tests/test_hall_diffusion_partial_raw_evidence.py`.

## Mid-range DIFFUSION and BANDWIDTH dispatch probes

`HALL_DIFFUSION_DISPATCH_50_TO_51_V1.json` and `HALL_BANDWIDTH_DISPATCH_50_TO_51_V1.json` each contain a separate matched no-edit/edit pair at display 50→51. They record the 0x71C2 dispatch snapshot, `(A3+8)` selector and table target, A6 RAM context, and complete ordered GPR group with host cycles/caller PCs. The pre-existing display sweeps are referenced by hash and were reused. The DIFFUSION evidence covers 0–99. BANDWIDTH evidence currently covers 0–87; the available captures do not support a claim for 88–99. Neither probe infers a coefficient formula.
