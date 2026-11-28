# HALL joint parameter interaction evidence

## Automated eight-control HALL pilot

`HALL_EIGHT_CONTROL_AUTOMATED_DISCOVERY_V1.json` records the one-boot OS 3.53 Variation 1 pilot for all eight manual HALL controls. It includes LCD baselines and reversible one-step edits, dispatch and handler groups, ordered host register requests/commits, first DSP-use observations, matched idle comparisons, timing, and explicit contamination/evidence limitations. DECAY's first Up is retained as a mixed refresh batch; only its state-specific selector-03 group is attributed. The pilot WAV is captured-only, not causal audio validation.

`HALL_FXESP_DESCRIPTOR_CROSSWALK_V1.json` links the local effect-file programming guide's parameter structure fields to the existing HALL RAM snapshot and run-03 dispatcher records. It records all eight Variation 1 descriptors, the `A3+8`/`FxESP` match, selector-to-handler fingerprints, observed ordered GPR destinations, and source hashes. Its selector-03 analysis now documents the optional second destination, the jointly calculated packed DECAY/LFD value, the shared coefficient refresh, and the ROOM descriptor-tail evidence limit. Validate it with `python3 -m jsonschema -i docs/hall_interaction_recovery/HALL_FXESP_DESCRIPTOR_CROSSWALK_V1.json docs/hall_interaction_recovery/hall_fxesp_descriptor_crosswalk.schema.json` and `python3 -m unittest tests/parameter_controls/test_hall_fxesp_descriptor_crosswalk.py`.

The source log and WAV remain in private local storage. Their hashes, along with the CLI binary and correlator hashes, are recorded in the JSON. The report is a captured transition pilot, not a full-range map for every control.

| HALL control | LCD before → Up → restored | Observed handler selector | Registers committed and first-used |
| --- | --- | --- | --- |
| DECAY TIME | 40 → 41 → 40 | `0x03` → `0xFFF9792C` | `0x6E, 0x5B, 0x03, 0x04, 0x05` |
| LOW FREQ DECAY | +6 → +7 → +6 | `0x05` → `0xFFF97922` | Shared five-register group; only `0x5B` changed in this step |
| DIFFUSION | 78 → 79 → 78 | `0x06` → `0xFFF97982` | `0x07, 0x09, 0x0A, 0x0B, 0x0C, 0x14` |
| HI FREQ DAMPING | 31 → 32 → 31 | `0x0A` → `0xFFF97A2C` | `0x6D, 0x6C` |
| HI FREQ BANDWIDTH | 86 → 87 → 86 | `0x0A` → `0xFFF97A2C` | `0x02, 0x00` |
| DETUNE RATE | 26 → 27 → 26 (AMT held at 9) | `0x0B` → `0xFFF97A4E` | `0x6A` |
| DETUNE AMT | 9 → 10 → 9 (RATE held at 26) | `0x0C` → `0xFFF97A66` | `0x68` |
| PRE-DELAY TIME | 30 → 31 → 30 | `0x07` → `0xFFF979CC` | `0x01, 0x08` |

Each non-DECAY control had a clean single-handler Up/Down pair against a matched idle window. DECAY's initial Up triggered a mixed refresh batch; the state-specific selector-`0x03` dispatch is isolated and the reverse transition is clean. The observed `0x7C/0x7D` writes remain unassigned.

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

## Mid-range DIFFUSION and BANDWIDTH dispatch probes

`HALL_DIFFUSION_DISPATCH_50_TO_51_V1.json` and `HALL_BANDWIDTH_DISPATCH_50_TO_51_V1.json` each contain a separate matched no-edit/edit pair at display 50→51. They record the 0x71C2 dispatch snapshot, `(A3+8)` selector and table target, A6 RAM context, and complete ordered GPR group with host cycles/caller PCs. The pre-existing display sweeps are referenced by hash and were reused. The DIFFUSION evidence covers 0–99. BANDWIDTH evidence currently covers 0–87; the available captures do not support a claim for 88–99. Neither probe infers a coefficient formula.
# HFD display lookup checkpoint

`HALL_HFD_ROM_DISPLAY_LOOKUP_CANDIDATE_V1.json` and
`../../tools/hall_hfd_display_reference.py` record a local-ROM-backed reference
for the HALL Variation 1 HI FREQ DAMPING display conversion. The ROM table
reproduces all 198 captured directional arrivals (128 pair-state codes and 100
display values). A targeted Up/Down CPU trace now captures raw A6 bytes `0x28`
and `0x29`, the executed `0x004A3E` to `0x004A4A` lookup path, and LCD values 31
and 32. This is separate from selector 0A's raw-to-GPR calculation. The CPU
formatter path is directly verified for those two states; the other 126 state
codes are matched to the ROM table through the existing full-range capture.
No production or audio behavior is claimed.

The hash-bound trace and focused regression are in
`HALL_HFD_DISPLAY_CONVERSION_RUNTIME_TRACE_V1.json` and
`tests/parameter_controls/test_hall_hfd_display_reference.py`.

Run locally with the proprietary OS ROM pair present:

```sh
python3 tools/hall_hfd_display_reference.py --validate
python3 -m unittest tests/parameter_controls/test_hall_hfd_display_reference.py -v
```
