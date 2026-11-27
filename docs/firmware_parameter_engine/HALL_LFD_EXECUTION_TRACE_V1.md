# HALL DECAY / LOW FREQ DECAY execution trace (bounded evidence)

This report records the exact firmware path and ordered ES5510 host writes observed for repeated HALL Variation 1 LOW FREQ DECAY transitions around `+6`. It does not claim a full-range LFD transform or a recovered coefficient formula.

## Finding

At fixed DECAY raw code `0x34` (52), two separate reversible `+6 -> +5 -> +6` loops produced the same result. The LFD raw byte changed at RAM address `0x02A6EE`; the adjacent DECAY raw byte at `0x02A6ED` remained `0x34`.

| Edit | Display transition | Raw write at `0x02A6EE` | Ordered host writes (24-bit payload) |
|---|---|---|---|
| up | LFD `+6 -> +5` | `08 -> 07`, PC `0x005080`, cycle `448345454` | `6E=00340000, 5B=00070034, 03=00340000, 04=00CC0000, 05=006ADFFF` |
| down | LFD `+5 -> +6` | `07 -> 08`, PC `0x0050D8`, cycle `452702034` | `6E=00340000, 5B=00080034, 03=00340000, 04=00CC0000, 05=006ADFFF` |

The same five-write sequence and values repeated in a second up/down loop. Thus, for these states, the 24-bit GPR `0x5B` payload is observed as `0xLL00DD`: bits 23–16 carry the LFD-derived byte and bits 7–0 carry the DECAY raw byte. The LFD-derived byte equals the raw byte for the sampled interior values; the arithmetic below shows why it can differ at saturation. This is not a general claim about all values or variations.

Independent parameter-recovery captures extend the check at DECAY raw `0x35`: LFD `+6/+5/+4` corresponded to GPR `5B` values `080035/070035/060035`, while the other four writes remained `6E=00350000, 03=00350000, 04=00CB0000, 05=006A0DFF`. At fixed DECAY `0x35`, a DECAY `40 -> 41` edit changed those other four values to `00350000/00350000/00CB0000/006A0DFF` while the GPR `5B` LFD byte remained `08` or `07` according to the selected LFD state. This supports a packed-state interpretation of GPR `0x5B` and shows that the rest of the write group depends on DECAY in the sampled neighborhood.

The four unchanged writes are **re-emitted** on LFD edits. Comparison with DECAY raw `0x34` versus `0x35` shows those four payloads change with DECAY in this neighborhood. Their values are not enough to distinguish recomputation from cached values copied into a complete write group.

## Verified GPR 0x5B arithmetic

The same trace executes the callback selected by the byte `5` at `(A3+8)` through the routine table based at `0xFFFF8048`: indexed entry `+0x14` points to `0xFFF97922`. The call chain and instructions in the loaded ROM are:

```text
FFF97922  subq.l #1,A6
FFF97924  bsr.w  FFF9792C
FFF97928  addq.l #1,A6
FFF9792A  rts
FFF9792C  moveq   #0,D2
FFF9792E  move.b  (A6),D2b
FFF97930  swap    D2
FFF97932  move.b  (A2)+,D1b
FFF97934  jsr     FFFF8030       ; host-write trampoline
FFF97938  move.b  (A2)+,D1b
FFF9793A  beq.b   FFF97960
FFF9793C  move.b  (1,A6),D2b
FFF97940  ext.w   D2w
FFF97942  moveq   #0,D0
FFF97944  move.b  (A6),D0b
FFF97946  add.w   D0w,D2w
FFF97948  bpl.b   FFF9794E
FFF9794A  moveq   #0,D2
FFF9794C  bra.b   FFF97958
FFF9794E  cmp.w   #0x7f,D2w
FFF97952  ble.b   FFF97958
FFF97954  move.w  #0x7f,D2w
FFF97958  sub.w   D0w,D2w
FFF9795A  swap    D2
FFF9795C  jsr     FFFF8030       ; host-write trampoline
```

This code interprets the LFD state byte at `(A6+1)` as signed 8-bit (`EXT.W`), while DECAY at `(A6)` is zero-extended unsigned (`MOVEQ #0` then `MOVE.B`). Let `r = sign_extend_i8(LFD_raw)` and `d = unsigned(DECAY_raw)`. The high payload byte produced for `0x5B` is:

```text
q = clamp(r + d, 0, 127) - d
GPR5B = (q & 0xff) << 16 | (d & 0xff)
```

The lower `0..127` clamp applies to the intermediate sum; after subtracting `d`, the effective high byte is bounded to `[-d, 127-d]`. This is a concrete joint DECAY/LFD interaction, not a coefficient interpolation. In the captured interior point, `r=8`, `d=52`, therefore `q=8` and GPR `0x5B=0x080034`. At the DECAY raw `0x35` interaction captures, the same routine predicts `0xLL0035` with `q=clamp(r+53,0,127)-53`; the observed `+4/+5/+6` payloads `06/07/08` agree for the supplied states.

The independent firmware caller-trace report is still needed to prove the callback stream byte `5` and the writes at the arithmetic callback's second trampoline call with register snapshots at each instruction. In the available CPU windows, the stream selector, computed table target `FFF97922`, both state bytes, execution of `FFF97922..FFF97934`, and the immediately following ordered `GPR 5B` payload are observed. The recovered static sequence plus matching live output strongly identifies this arithmetic path, but does not identify how the four coefficient GPRs are calculated or whether they are freshly recomputed versus resent from cached state.

## Executed instruction path

The emulator's instruction snapshots include the raw edit opcode, subsequent editor/update path, and the call to the ES5510 host writer. Ghidra was used to decode the executed RAM addresses from the post-run OS RAM snapshot; bytes at the two edit PCs are:

| PC | Bytes | Decoding | A6 in the trace at the instruction | Effect on live state |
|---|---|---|---|---|
| `0x005080` | `53 16` | `subq.b #1,(A6)` | `0x02A6EE` | LFD raw byte `08 -> 07` |
| `0x0050D8` | `52 16` | `addq.b #1,(A6)` | `0x02A6EE` | LFD raw byte `07 -> 08` |

Both paths continue through the observed RAM PCs `0x0050E2 -> 0x0058BA -> 0x005C22`, the editor/update path including `0x005A0A -> 0xFFA24E -> 0xFFC8A8 -> 0x012FBA..0x013094`, then the dispatch/caller path `0x005A0E -> 0x0071C2..0x0071DC -> 0xFFF97922..0xFFF97934 -> 0xFFFF8030 -> 0xFFF97662..0xFFF97690 -> 0xFFF97776..0xFFF97792`. The final host write PC is `0xFFF97792`.

`0x012FBA..0x013094` is the effect/editor-state dispatch and display-state update code observed in this path; it is not identified as the coefficient calculation. `0x0071C2..0x0071DC` performs an indirect callback dispatch. The present evidence establishes which raw byte is edited and which ordered host writes follow, but not the implementation behind the dispatched parameter transformation.

## Evidence provenance

Primary focused trace (private; ROM/firmware payloads are not copied into this repository):

- Raw instruction/emulator log: `/home/gamer/research/private-results/asr10-full-factory-parameter-recovery/v5-hall-lfd-cpu-trace/lfd-edge-instruction.log`
- SHA-256: `7e0724a143e8e6b7d8f0ec57fb317b78fefd8ef22b72ab4635176ea5e74df713`
- Parsed CPU trace: `.../lfd-edge-parsed-cpu-trace.json`
- SHA-256: `628117f563bf71c87c9547dd9c24c991ac0e3bdc035da1c4527a8ee0217100ac`
- Post-run OS RAM snapshot used for Ghidra instruction decoding: `.../os-ram-after-edge.bin`
- SHA-256: `310d0eef3d05b2c8e2cfee14e45e9b88561f5ea0d32d80c4ba72ade85b54908e`
- Trace harness source: full-factory-recovery commit `64d893ff6c396c366d13187db27e40601d41da14`, `src/asr10.cpp`, SHA-256 `83495bc7808d8130fe3bb81b907408550b113c3b6dd837483b4976990a290b7f`; caller tracing enabled with `ESP_CALLER_TRACE=1`.
- Ghidra: 12.1.4, Motorola 68000 big-endian. Analysis used only the post-run RAM snapshot and loaded boot-ROM mapping; no firmware bytes are published here.

The raw per-step host-write rows in the private log are at cycles `448347448` onward for the first decrement group and `452703998` onward for the reverse group. Parsed windows record the memory byte transition at the preceding cycles listed above. Each pair was repeated twice in the same run. The broader sweep log is not used to claim full-range LFD completion.

Independent DECAY/LFD grid reported by the parameter-recovery owner:

- Baseline LFD `+6`: SHA-256 `c6e6fdae6a857ce9d1ee37ea13d4d23e8e7503bd7fabbb6fc946b14471bfe161`
- LFD `+5`: SHA-256 `4eef7b919cfceaa6200a53f4fa05218c03a00d1630740077c3b866a38bbf7ba8`
- LFD edit at DECAY raw `0x35`: SHA-256 `1a5c450a387b67d71157797b051f4810808546e0ef7f572d252065ffb2dca4f5`

Those additional captures are separately owned evidence; this report records the supplied results and hashes, not their full trace files.

## Reproduction / address decoding

The isolated research worktree `research/asr10-parameter-engine-hall-trace` contains the Ghidra scripts used to decode only trace-selected addresses. With the local Ghidra project and private snapshot available:

```sh
analyzeHeadless <private-ghidra-project> <project-name> -process '*' -noanalysis \
  -scriptPath tools/ghidra_scripts \
  -postScript DumpTracePCs.java 0x005080 0x0050d8
```

The emulator trace itself can be parsed using the existing `tools/parameter_controls/extract_parameter_cpu_trace.py`; point it at the private instruction log and write the JSON outside the repository. Do not commit OS RAM, ROM, captured proprietary payloads, or full trace logs.

## Limits / next useful trace

- Supported here: LFD signed-byte interpretation and the exact GPR `0x5B` saturation arithmetic; LFD `+4..+6` examples; DECAY raw `0x34..0x35` in the low byte; repeated reversible `+6/+5` paths at fixed DECAY raw `0x34`.
- Not supported: a complete legal-domain display/raw mapping, low/mid/high DECAY boundary validation, reverse edit ordering across a two-parameter grid, coefficient formulas for GPRs `0x03/0x04/0x05`, or generalization to other variations/effects.
- Validate arithmetic at negative and positive saturation boundaries with controlled same-checkpoint edits, both DECAY-first and LFD-first, at low/mid/high DECAY values. Add CPU snapshots for the callback's second host-write call if full register-state corroboration is needed. To resolve coefficient recalculation versus cache re-emission, compare executed reads/writes for GPRs `0x03/0x04/0x05` across those same transitions.
