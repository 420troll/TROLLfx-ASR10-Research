# HALL HFD, DIFFUSION and BANDWIDTH trace attribution

This is a bounded attribution report over existing captures. It records only instruction/host-write facts present in those artifacts. It does **not** infer parameter selectors, raw-state addresses, or coefficient arithmetic from nearby writes.

## Results

| Control | Existing capture evidence | Attributed execution | Selector / table entry | Edited raw-state offset | Arithmetic conclusion |
|---|---|---|---|---|---|
| HI FREQ DAMPING | Matched 31→32 caller trace; separate display sweep | Event records label the host activity at `0xFFF97792`. Static decode of the associated OS call sites: `0xFFF97694: jsr 0xFFFF9B28.w`, followed by `0xFFF97698: jmp 0xFFFF9BFA.w`. In the matched run 7C has 38 events with caller return PC `0xFFF97694`; 7D has 38 there and one each at `0xFFF9743E` and `0xFFF974FA`. Five events each to 6C/6D occur in the immediate edit group. | Not established. The captured 68000 windows are triggered by GPR 6E and trace the co-emitted DECAY/LFD callback, not the HFD raw edit callback. | Not established by the available CPU snapshots. Do not use `A6=0x02A6ED` from the co-emitted DECAY/LFD path as HFD's offset. | Not established. Static call-site instructions and host-write values do not reveal the coefficient transform. |
| DIFFUSION | Original OS display sweep: 198/198 requested transitions, display path 78→0→99→78. | The per-transition write records identify host writer PC `0xFFF97792`; this capture did not record caller PCs or CPU instruction windows. | Not established. | Not established. | Not established. Captured writes are evidence of a transition-associated write stream, not proof that every write belongs to DIFFUSION or of a formula. |
| HI FREQ BANDWIDTH | Original OS display sweep: 86→0→50→86; verified lower-span artifact covers all downward states to 0 and restores through the overlap to 86. | The per-transition write records identify host writer PC `0xFFF97792`; no caller CPU trace is present in this capture. | Not established. | Not established. | Not established. The source artifact includes a startup write group for GPR 02/00, but it is not evidence of the control's live-edit calculation. |

## Shared dispatcher evidence (scope-limited)

The separate HALL DECAY/LFD instruction trace establishes a concrete example of the firmware's callback-table mechanism: selector byte `5` at `(A3+8)` indexes offset `0x14` in the table at `0xFFFF8048`, selecting `0xFFF97922`. This example is specific to the DECAY/LFD write stream. It does not establish that HFD, DIFFUSION, or BANDWIDTH use selector 5 or the same table target. The input traces for those three controls lack the executed 68000 instruction snapshots needed to recover their selector bytes and callback targets.

The HFD matched trace's two 6E-triggered windows include the following later ordered HALL writes: `6E=00340000`, `5B=00080034`, `03=00340000`, `04=00CC0000`, `05=006ADFFF`. These confirm the DECAY/LFD branch is running in those windows; they cannot be attributed to HFD. Static decode of the observed callback-site neighborhood identifies `0xFFF97694` as a call to `0xFFFF9B28.w` followed by a jump through `0xFFFF9BFA.w`. The target routines are outside the imported OS payload, so their behavior is not decoded here. `0xFFF9743E` decodes as `bne.b 0xFFF97452`; `0xFFF974FA` is `add.l #0x1ff,D1` within the small `FUN_fff974f8` routine. These return-PC observations are not evidence that either instruction calculates HFD coefficients. The payload also decodes `0xFFF97792` as `bclr.b #3,(0xFFFF8435).w` followed by `jmp 0xFFF942F0.l`; this establishes code bytes at that address, not a coefficient routine. The captured event PC label must not be treated as proof that this instruction itself is the parameter writer.

## Evidence provenance

These raw files remain private and are not copied into this repository. Paths and hashes identify the exact local inputs:

| Evidence | Private path | SHA-256 | What it establishes |
|---|---|---|---|
| HFD matched 31→32 log | `/home/gamer/research/private-results/asr10-hfd-sweep-20261126/matched-caller-control/single_31_to32/single_31_to32.log` | `ccf48c3096e6bb06093bf0bca5802fa2280cae7db48bc300ebbf3d386bc7db60` | Caller attribution for GPR 7C/7D and exact HFD edit's host-write activity; two 6E-triggered instruction windows. |
| HFD full-range display log | `/home/gamer/research/private-results/asr10-hfd-sweep-20261126/range-scan/slot-01-hi-freq-damping.log` | `17c36a0177f771040482a9c2a042ecacfd2f77684f5a7d162f69ec1e096480e3` | HALL Var 1 display sweep evidence. |
| HFD full-range report | `/home/gamer/research/private-results/asr10-hfd-sweep-20261126/range-scan/slot-01-hi-freq-damping-report.json` | `b4b92126eeff29f78eb673578be801b226b518bbb8d839104ae323e155f1ac18` | Captured display/transition metadata. |
| DIFFUSION sweep log | `/home/gamer/research/private-results/asr10-time-mod-control/hall-diffusion-full-restore/hall-diffusion-full.log` | `9896d81406572b76ff34d007cb8e9adf5b3b8faa25a39b0090c972e2b038b57f` | 198/198 display transitions and ordered host-write stream. |
| DIFFUSION sweep report | `/home/gamer/research/private-results/asr10-time-mod-control/hall-diffusion-full-restore/hall-diffusion-full.json` | `8d267a8b4a11d0d5f2ada0c0ebb3780ce42b1f363511b16cc100f8110051a681` | Display/transition metadata and host-write PCs. |
| BANDWIDTH lower-span log | `/home/gamer/research/private-results/asr10-time-mod-control/hall-bandwidth-lower-span/hall-bandwidth-lower-span.log` | `97d713e5a8605650b8effc2083ea303093876a49ce3c3df22ff7827099f2fab8` | Display path and ordered host-write stream. |
| BANDWIDTH lower-span report | `/home/gamer/research/private-results/asr10-time-mod-control/hall-bandwidth-lower-span/hall-bandwidth-lower-span-verified.json` | `18fea4081e626433e74a18c925b8b6cbc1fb25fec8f4e41b8520f5ddd78167ba` | Verified path `86 down to 0, up to 50, up to 86`; expected transitions completed. |
| DECAY/LFD dispatcher report | Repository artifact `HALL_LFD_EXECUTION_TRACE_V1.md` | `ff61415dadcf1232f5f1e00ec362c65344cb7060d64a4f1ccd9f01b0c3d2be22` | Selector 5/table target 0xFFF97922 for the DECAY/LFD stream only. |

## Next evidence needed

To recover the three controls' selectors and handlers, collect a narrowly scoped original-OS CPU trace around one known HFD edit and one DIFFUSION edit (then BANDWIDTH), with the same instruction-window instrumentation that exposed `(A3+8)` during DECAY/LFD. Each trace must include the live parameter data address, selector byte, table entry pointer, and execution through the host-write trampoline. Existing display sweeps are reusable for value coverage; they need not be repeated. No coefficient mapping should be generated until the traced callback and its ordered writes are correlated.

For this static cross-check, the local OS 3.53 payload was imported in Ghidra 12.1.4 as big-endian Motorola 68000 raw code at `0xFFF80000` (195,584 bytes; private input SHA-256 `2f9db68847002ce0af4c9ab4f364f12d27088ef1f02edc5c4971012f6cb5ee90`). `tools/ghidra_scripts/DumpTracePCs.java` was used to force decode only the observed PCs. This is an analyst-local static decode of the original OS payload and does not make the payload distributable. Reproduction used `analyzeHeadless` with `-loader BinaryLoader -loader-baseAddr 0xfff80000 -processor 68000:BE:32:default`, followed by `-process os353-payload-private.bin -noanalysis -postScript DumpTracePCs.java fff9743e fff974fa fff97694 fff97698 fff97792 fff97798`.
