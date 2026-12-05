# ROM-12 callback correction follow-up — 2026-12-05

This follow-up publishes the remaining derived evidence from the existing original-OS captures. It complements [the callback correction handoff](ROM12_CALLBACK_CORRECTION_HANDOFF.md) and its pinned evidence set. It does not repeat the established shared smoothing arithmetic or four target calculations.

Machine-readable vectors and complete captured callback write sequences: [remaining-callback-evidence-2026-12-05.json](../research/evidence/rom12/remaining-callback-evidence-2026-12-05.json).

## Cutoff display and raw anchors

The descriptor raw base is A5+05. Endpoint captures reached display 0/raw 00/GPR85 000000 and display 99/raw 7F/GPR85 7F0000 for V2, V3, and V4. Reversible one-step edits established these exact local mappings:

| Variation | Default display/raw | One step up | Restored |
|---|---:|---:|---:|
| V2 | 14 / 12 | 15 / 13 | 14 / 12 |
| V3 | 2 / 03 | 3 / 04 | 2 / 03 |
| V4 | 4 / 06 | 5 / 07 | 4 / 06 |

These are measured anchors, not a complete 0–99 lookup table.

V4 display 4 initializes raw base 06 because the firmware descriptor initialization directly writes 06 at A5+05 while the UI displays 4. The reversible edit writes 07 for display 5, then restores 06 for display 4. Raw 05 came from an assumed nearest-integer conversion; it was not observed. The capture establishes the actual initialized value and adjacent edit behavior, but not the full UI conversion rule.

## Modulation fields and source words

The descriptor records initialize at PC F8B7AC. The three relevant byte offsets are cutoff base +05, source selector +12, and modulation amount/scale +13.

| Variation | A5 | +05 base | +12 selector | +13 scale | Displayed amount anchors |
|---|---:|---:|---:|---:|---|
| V2 | 2A7E8 | 12 | 00 | 00 | WHEEL+0 |
| V3 | 2A7FC | 03 | 05 | 20 | KBD+25 → 20; KBD+26 → 21 → restored 20 |
| V4 | 2A810 | 06 | 03 | 40 | PEDAL+50 → 40; PEDAL+51 → 41 → restored 40 |

The callback reads a signed 16-bit source word and multiplies at PC 2A788 with MULS.W D1,D0. At these measured amount anchors, the effective signed multipliers are 0040 for V3 and 0080 for V4. Derived boundary vectors for source words 0000, 7FFF, 8000, and FFFF are in the JSON artifact; the negative endpoint clamps to zero.

The real source calculations remain unresolved:

- V3 KBD reads A4+1A at 14A2. Panel-key and MIDI-note stimuli (notes 36, 66, and 96 at velocity 127) left the selected word at 0000. No nonzero live KBD source contribution was captured.
- V4 PEDAL reads A4+10 at 1498. The selected word remained 0000 during an analog channel 4 sweep through 0, 256, 512, 768, and 1023. An earlier existing callback-operands capture observed 1200 in a different context; the relationship between pedal input and that word is not established.
- A separate word at A4+22 read 1050 during stimulus. It is not the selected KBD source and is unattributed.

## Startup state, variation switching, and GPR85

At cold start, the first captured V2 callback read D1=00000000 from A6=FFFF8000; the state later settled at 11FFFD. The V2–V4 callback variants use this shared retained CPU state cell. Switching V2→V3 retained 11FFFD; switching V3→V4 read 030000 from the state cell. No per-variation state reset or descriptor reinitialization was observed during the captured switches. A separate in-OS reset/factory-reset action was not captured, so reset semantics remain unverified.

Descriptor initialization populated the V2–V4 records during program/editor setup. Later variation switches selected existing records; parameter edits changed their corresponding field.

GPR85 is the DSP parameter register. The observed host-side writer PC is FFF97792 for immediate editor targets and later callback writes. The retained CPU accumulator at FFFF8000 is separate from GPR85; do not infer one directly from the other. The editor writes the new target immediately, then callbacks write the smoother values in order. The JSON artifact lists all recovered V2–V4 sequences.

The startup capture's ordered GPR85 writes were 000000 at 44.444 s, 1D70A3 at 44.452 s (role not attributed), immediate V1 target 170000 at 44.482 s, and first observed smoother output 05C000 at 44.486 s. In the switch trace, the first smoother writes followed the direct targets by 3–10 ms. Exact elapsed phases are listed per transition in the JSON; the startup timing marks first GPR85 activity, not an exact callback-entry timestamp.

Callback interval medians were 357 DSP frames in every variation, with the observed histograms and CPU cycle ranges recorded in the JSON. DSP rate for frame conversion was 29,761.895 Hz.

## DSP consumption and integration boundary

The existing V1 FC18→19 transaction verifies that the DSP consumed the ordered values at PC 0F MAC-right (value_match=true). The new V2–V4 sequences establish editor-write and callback-write ordering, but do not include a synchronized PC 0F DSP-consumption trace. Keep that distinction in integration.

This publication contains derived numerical evidence only. It excludes raw captures and proprietary firmware and does not modify approved builds or production binaries.
