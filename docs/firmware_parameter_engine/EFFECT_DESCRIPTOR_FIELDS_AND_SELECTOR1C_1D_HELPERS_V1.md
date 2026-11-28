# Effect descriptor fields and selector 1C/1D helper bases

## Summary

The guide-defined effect parameter record and the selector-1C/1D helper's `A1` data base are distinct address spaces. This distinction resolves a potential offset-name collision:

- In an **effect file**, the guide's header offsets `+0x36`, `+0x38`, and `+0x3A` are `FxParamListStart`, `FxParamListLast`, and `FxParamListCurr`.
- In the sampled **selector-1C/1D helper**, `A1` is loaded from OS global pointer `word(0x0E92)` and equals `0xFFFA1908`. Here `A1+0x36` and `A1+0x38` are OS metadata lookup fields used by helper code. They are not the effect header list pointers because A1 is not the effect-file base.

## Effect-file descriptor layout

The local ES5510/effect-file programming guide documents the numeric record at offsets relative to the parameter structure:

| Offset | Field | Meaning supported by guide |
|---:|---|---|
| `+0` | `FxParmAttrib | FxDirectDial` | Attribute/direct-dial byte |
| `+1` | `FxParmType` | One-byte parameter data/display format code |
| `+2`, `+3` | `FxLoLimit`, `FxHiLimit` | Numeric descriptor bounds; do not assume they equal displayed range |
| `+4` | `FxParamVar` | Word offset in the selected VAR storage segment |
| `+6` | `FxDisplayText` | Effect-relative word pointer to the label |
| `+8` | `FxESP` | Four-byte field related to the ESP program; its complete bytecode semantics are not specified by the guide |

Text records replace the two numeric bound bytes with a pointer to `FxTextParams`, but retain `FxParamVar` at `+4`, `FxDisplayText` at `+6`, and `FxESP` at `+8`. The effect parameter list is a sequence of effect-relative word pointers; the list boundaries and each record's type must be respected. The guide also permits complex records/control code, so fixed-size sequential walking is not a safe general parser assumption.

### Verified ROM-01 HALL descriptor

The existing HALL Variation 1 RAM image places the effect base at `0x02A400`; the verified DECAY TIME parameter structure is at `A3=0x02A4BE`:

| Descriptor bytes | Interpreted field |
|---|---|
| `03` | attribute/direct-dial byte |
| `02` | `FxParmType = ParmNumeric99` |
| `00 7F` | stored descriptor limits, not the LCD range |
| `00 03` | `FxParamVar = 0x0003` |
| `02 1E` | `FxDisplayText = effect_base + 0x021E`; resolves to `DECAY TIME` in the snapshot |
| `03 6E 5B 7F` | `FxESP` longword at `A3+8` |

The independent dispatcher trace for this descriptor reads selector byte `03` at `A3+8`, indexes the handler table rooted at `0x8048`, and reaches `0xFFF9792C`. The remaining three FxESP bytes act as handler-specific operands/configuration; they are not a complete literal list of every destination GPR.

## Selector 1C/1D helper interpretation

Correctly mapped OS 3.53 boot-ROM code dispatches selector `1C` to `0xFFFB792C` and selector `1D` to `0xFFFB799C`. In the sampled helper calls both routines load `A1` from absolute word slot `0x00000E92`; that slot contains `0xFFFA1908`, an OS metadata-data base. Runtime A3/A6 values differ from this A1 base.

Observed helper operations at that OS base:

- `word(A1+0x36) = 0x0074` supplies a relative root for a word-indexed metadata table. The helper uses the byte at `(A6)` as its index and obtains relative metadata address `0x00BC` in the representative 1C case.
- `word(A1+0x38) = 0x00B0` supplies a relative common-structure offset. The helper forms `A2 = A1 + 0x00B0 - 0x000E`, then consults a field at the resulting structure's `+4` (observed word `0x023A`).
- Selector 1D uses the structurally parallel routine with an eight-byte-shifted shared metadata record path.

These exact operands and helper uses are observed in the sampled metadata trace. The programming guide does not name the OS metadata structures at these offsets. Accordingly, the supported description is “metadata table root” and “common metadata structure offset,” not a guessed source-level field name. These routines prepare/copy OS-side parameter metadata/value fields; their sampled windows contain no ES5510 host writes or DSP-use events and they are not demonstrated coefficient calculators or complete LCD formatters.

## Provenance and limits

Guide provenance is the local programming-guide PDF SHA-256 `997f40169912eb7ad6a4fec34e04e50e6339842205ecd576d5b33fa5c67101b4`; its layout-preserved extraction SHA-256 is `324cd11de00fbc1398a3023be6d6e05d615d3be88ae5ae6698b9a627ce4e4ed6`. Relevant sections are the global effect header (printed pp. 3–4), parameter list (pp. 4–5), and parameter structures (pp. 5–6). The tracked HALL descriptor crosswalk is `docs/hall_interaction_recovery/HALL_FXESP_DESCRIPTOR_CROSSWALK_V1.json`, SHA-256 `b137c08a09590328ad7c23a02ea55a0b671bfc18500afb83bca36c4330e96e32`. The selector helper analysis is commit `92e12c5` on `research/asr10-parameter-engine-hall-trace`, artifact `docs/firmware_parameter_engine/SELECTOR1C_1D_PARAMETER_DESCRIPTOR_HELPERS_V1.json`, SHA-256 `02a6b9c624fedca4883c9e92bcf610d3a0e34ee0d3b1ca8c5db6aec5cd48be53`; its representative runtime trace SHA-256 is `6ad76e5b39af739ae87dad377b3512ca5b368c8130c55d013b9dc434c294fc0c`. The HALL RAM snapshot is private, SHA-256 `310d0eef3d05b2c8e2cfee14e45e9b88561f5ea0d32d80c4ba72ade85b54908e`. Proprietary PDFs, ROMs, RAM images, and raw traces remain local.

This reconciles the named descriptor fields and observed offsets without assigning unknown names to the OS `A1` metadata words or undocumented meaning to FxESP operands. The selector helper captures do not exhaustively execute every conditional branch or verify every effect's layout.
