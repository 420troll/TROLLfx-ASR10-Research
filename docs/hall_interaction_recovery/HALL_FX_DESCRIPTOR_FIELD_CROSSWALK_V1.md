# HALL effect descriptor field crosswalk (V1)

This read-only note maps the requested effect-header and parameter-descriptor
addresses to the local effect-file programming guide and one verified HALL
descriptor. It records structure semantics, not a general-purpose parser or a
DSP formula.

## Sources and provenance

- Local guide: `/home/gamer/research/private-results/es5510-reference-documents/es5510-programming-guide.pdf`, SHA-256 `997f40169912eb7ad6a4fec34e04e50e6339842205ecd576d5b33fa5c67101b4`.
- Descriptor cross-check: `/home/gamer/research/private-results/asr10-pass-b-fxesp-descriptor-analysis-20261127/REPORT.md`, SHA-256 `0a3a7021acf44151b45cb9d6bfdf876a18f970700d419d2d71f3071249a88a06`.
- HALL RAM snapshot: `/home/gamer/research/private-results/asr10-full-factory-parameter-recovery/v5-hall-lfd-cpu-trace/os-ram-after-edge.bin`, SHA-256 `310d0eef3d05b2c8e2cfee14e45e9b88561f5ea0d32d80c4ba72ade85b54908e`.
- The guide citations below use the line numbers of the layout-preserved extraction `es5510-programming-guide.pdf.layout.txt`; printed PDF page numbers are also given.

## Header address interpretation

For this ROM-01 HALL snapshot, `A1 = 0x02A400`, the effect-file base. The guide defines A1 as the start of the effect file (printed p. 1; extraction lines 38–40). Its header declares a 32-bit `FxSize` at offset `+34`, followed by the 16-bit `FxUcode` at offset `+38`; `FxUcode` is relative to A1 (printed p. 4; extraction lines 193–196).

| Address | Snapshot bytes | Correct field interpretation | Resolved observation |
|---|---|---|---|
| `A1+34..37` | `00 00 06 7A` | `FxSize`, a 32-bit value | `0x0000067A` |
| `A1+36..37` | `06 7A` | The low 16-bit half of `FxSize`; **not an independent header field** | `0x067A` |
| `A1+38..39` | `03 22` | `FxUcode`, 16-bit effect-relative offset | `0x0322`; relative target `A1+0x0322 = 0x02A722` |

Thus interpreting `A1+36` as a standalone 16-bit field would misalign the header. `A1+38` is the start offset of the effect's ESP microcode, not an absolute 68000 address. The guide's header comments explicitly distinguish the `dc.l FxSize` and following `dc.w FxUcode` fields (printed p. 4, extraction lines 193–196).

## Verified DECAY TIME parameter at A3

In the same HALL image, `A3 = 0x02A4BE` points to the DECAY TIME numeric parameter descriptor. The guide's numeric structure puts `FxParmType` at `A3+1`, low/high metadata at `+2/+3`, `FxParamVar` at `+4..5`, `FxDisplayText` at `+6..7`, and the four-byte `FxESP` field at `+8..11` (printed p. 6; extraction lines 317–326). The guide defines type `$02` as `ParmNumeric99` and says the type selects data/display format (printed pp. 2–3; extraction lines 117–153). The guide defines `FxParamVar` as an offset from the selected VAR storage segment (printed p. 5–6; extraction lines 308–313 and 336–341).

| Field | Address/value in snapshot | Evidence-bounded meaning |
|---|---|---|
| `FxParmType` | `A3+1 = 0x02` | `ParmNumeric99` type code. This identifies the format class; it does not alone prove the complete LCD range or the raw-to-display conversion. |
| limits | `A3+2..3 = 0x00, 0x7F` | Descriptor limit bytes. They are not the asserted HALL DECAY LCD endpoints; the guide describes these as parameter minimum/maximum storage metadata, while the separate OS observations establish display 0–99 and 128 raw states. |
| `FxParamVar` | `A3+4..5 = 0x0003` | Offset 3 into the active VAR segment. Header `FxVar1` is `A1+0x02EA`, so this sample's byte address is `0x02A400 + 0x02EA + 3 = 0x02A6ED`; the snapshot byte there is `0x34`. This is a stored raw/state byte, not the displayed value. |
| `FxDisplayText` | `A3+6..7 = 0x021E` | Effect-relative text pointer. Resolves to `A1+0x021E = 0x02A61E`, whose bytes begin `DECAY TIME\0`; this identifies the label. |
| `FxESP` | `A3+8..11 = 03 6E 5B 7F` | Four-byte parameter-to-ESP descriptor. The local guide calls it “related to the ESP program” but does not specify its encoding (printed p. 5–6; extraction lines 280–286 and 319–326). |

## Runtime evidence and limits for FxESP

The existing Pass B report records the same HALL DECAY descriptor and an independent run-03 dispatch observation: the OS reads the first byte at `A3+8` (`0x03`) as a selector, and selector `0x03` resolves to handler `0xFFF9792C` (Pass B report, sections “Finding” and “Descriptor cross-reference,” especially lines 8–16 and 31–42). The trace associates the handler with a DECAY edit. Its observed host-write group includes GPRs `0x6E, 0x5B, 0x03, 0x04, 0x05`, but the report marks the relevant DECAY window mixed with delayed/refresh dispatches.

Do not interpret `03 6E 5B 7F` as a literal exhaustive list of output GPR destinations. In particular, the fourth byte `0x7F` and the full handler-specific semantics have not been decoded. The selector/handler association is observed; exact operand semantics and coefficient calculations remain unresolved. The HALL DECAY display/raw-state mapping comes from separate OS capture evidence, not from `FxParmType`, limit bytes, or this four-byte field.

## Parsing cautions

- Follow the effect parameter-list pointers, which the guide says are effect-relative (printed p. 5; extraction lines 223–231).
- Do not assume all parameter structures are fixed 12-byte records: the guide warns that control code may be inserted between parameters (printed p. 6; extraction lines 343–345).
- Resolve `FxParamVar` through the selected VAR base, rather than treating it as an absolute pointer.
- Keep descriptor storage limits, display formatting, raw-state conversion, and resulting DSP writes as separate evidence layers.
