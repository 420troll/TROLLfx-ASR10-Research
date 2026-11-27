# HALL LFD/DECAY joint register arithmetic and execution trace

This report establishes the exact signed-byte and saturation arithmetic that produces the HALL Variation 1 GPR `0x5B` payload, and ties it to the original OS callback path. Its validation uses two existing one-dimensional range traces. All completed transitions match; the LFD trace observed 251 distinct raw bytes, not a complete 256-code sweep. The display-to-raw lookup and the other four coefficient calculations remain separate unknowns.

## Finding

At fixed DECAY raw code `0x34` (52), two separate reversible `+6 -> +5 -> +6` loops produced the same result. The LFD raw byte changed at RAM address `0x02A6EE`; the adjacent DECAY raw byte at `0x02A6ED` remained `0x34`.

| Edit | Display transition | Raw write at `0x02A6EE` | Ordered host writes (24-bit payload) |
|---|---|---|---|
| up | LFD `+6 -> +5` | `08 -> 07`, PC `0x005080`, cycle `448345454` | `6E=00340000, 5B=00070034, 03=00340000, 04=00CC0000, 05=006ADFFF` |
| down | LFD `+5 -> +6` | `07 -> 08`, PC `0x0050D8`, cycle `452702034` | `6E=00340000, 5B=00080034, 03=00340000, 04=00CC0000, 05=006ADFFF` |

The same five-write sequence and values repeated in a second up/down loop. Thus, for these states, the 24-bit GPR `0x5B` payload is observed as `0xLL00DD`: bits 23–16 carry the LFD-derived byte and bits 7–0 carry the DECAY raw byte. The LFD-derived byte equals the raw byte for the sampled interior values; the arithmetic below shows why it can differ at saturation. This is not a general claim about all values or variations.

Independent parameter-recovery captures extend the check at DECAY raw `0x35`: LFD `+6/+5/+4` corresponded to GPR `5B` values `080035/070035/060035`, while the other four writes remained `6E=00350000, 03=00350000, 04=00CB0000, 05=006A0DFF`. A matched LFD `+6` capture before and after DECAY `40 -> 41` shows the four non-`5B` values change from `6E=00340000, 03=00340000, 04=00CC0000, 05=006ADFFF` to the raw-`0x35` group above. This supports a packed-state interpretation of GPR `0x5B` and shows that the rest of the write group depends on DECAY in this sampled neighborhood.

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
t = r + d
q = clamp(t, 0, 127) - d
GPR5B = (q & 0xff) << 16 | (0 if t < 0 else d)
```

The lower `0..127` clamp applies to the intermediate sum; after subtracting `d`, the effective high byte is bounded to `[-d, 127-d]`. The lower-bound branch (`t < 0`) uses `MOVEQ #0,D2`, clearing the preserved DECAY word too, so the GPR 0x5B low payload byte is zero in this branch. At `t == 0` the nonnegative path preserves `d`; the upper-clamp branch also retains `d`.

No scaling or multiplication appears in this joint register routine: it sign-extends the LFD raw byte and performs integer addition, clamping and subtraction. The original display-to-raw lookup is separate and is not recovered by this routine trace.

This equation was checked against two existing range traces using `tools/parameter_controls/validate_hall_lfd_write_trace.py`:

- LFD full-range sweep at fixed DECAY raw `0x34`: 385 completed steps across four segments, 385 matches, zero mismatches, zero missing writes. Its final restore is incomplete, so only completed steps are used.
- DECAY full-range sweep at fixed LFD raw byte `0x08`: 197 completed steps spanning DECAY raw `0..127`, 197 matches, zero mismatches, zero missing writes. This includes low, middle and high DECAY values.

Boundary checks at DECAY raw `0x34`: display `-41`, raw `0xCB`, gives sum `-1` and output `0xCC0000`; `-40`, raw `0xCC`, gives sum `0` and `0xCC0034`; `+59`, raw `0x4C`, gives sum `128` and `0x4B0034`; `+99`, raw `0x7F`, remains `0x4B0034`. The interior `r=8,d=52` gives `0x080034`. At high DECAY raw `0x7F`, LFD raw `8` gives `0x00007F`. Independent DECAY raw `0x35` captures at LFD `+4/+5/+6` match high-byte payloads `06/07/08` and low byte `35.

The available CPU windows observe stream selector `5`, the computed table target `FFF97922`, both state bytes, execution through `FFF97934`, and the immediately following ordered GPR 0x5B payload. The CPU window ends at the first trampoline write; later arithmetic is decoded statically and validated against all completed sweep outputs, but a CPU snapshot at the second trampoline call would add direct dynamic register corroboration. This does not identify how the four coefficient GPRs are calculated or whether they are freshly recomputed versus resent from cached state.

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
- Existing broad LFD sweep log: `.../slot-01-var1-low-freq-decay-range.log`, SHA-256 `878f885b556200f93126a131d5385bf841ac698a9bf5b5fbe68c232c57d42b57`.
- Derived broad-sweep check: 385 completed steps; 418 5B writes; 385 matches; zero formula mismatches; zero completed steps without a correlated write.
- Existing full DECAY sweep log: `/home/gamer/research/private-results/asr10-full-factory-parameter-recovery/v4-hall-decay-instruction-trace/slot-01-var1-decay-time-range.log`, SHA-256 `eedb43a1278cd7f179a8b596c583882a8935e19c1c7e9be1247e9a0df9f2a8cd`.
- DECAY sweep parsed CPU trace SHA-256: `127cd0ecbe5ef87848cfd85cff6fba27e00fa988caa0e8bd07cf826db0ae86f0`.
- Derived DECAY check: 197 completed steps; 229 5B writes; 197 matches; zero formula mismatches; zero completed steps without a correlated write. DECAY raw covered `0..127`, with LFD raw byte `0x08` held fixed.
- Post-run OS RAM snapshot used for Ghidra instruction decoding: `.../os-ram-after-edge.bin`
- SHA-256: `310d0eef3d05b2c8e2cfee14e45e9b88561f5ea0d32d80c4ba72ade85b54908e`
- Trace harness source: full-factory-recovery commit `64d893ff6c396c366d13187db27e40601d41da14`, `src/asr10.cpp`, SHA-256 `83495bc7808d8130fe3bb81b907408550b113c3b6dd837483b4976990a290b7f`; caller tracing enabled with `ESP_CALLER_TRACE=1`.
- Ghidra: 12.1.4, Motorola 68000 big-endian. Analysis used only the post-run RAM snapshot and loaded boot-ROM mapping; no firmware bytes are published here.

The raw per-step host-write rows in the private log are at cycles `448347448` onward for the first decrement group and `452703998` onward for the reverse group. Parsed windows record the memory byte transition at the preceding cycles listed above. Each pair was repeated twice in the same run. The broad LFD sweep is used only for its 385 completed steps; its final restoration is incomplete and it is not claimed complete.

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

- Supported here: LFD signed-byte interpretation and exact GPR `0x5B` saturation arithmetic over 385 completed LFD steps at DECAY raw `0x34` and 197 completed DECAY steps over raw `0..127` at LFD raw `0x08`, plus the DECAY raw `0x35` LFD `+4..+6` grid.
- Not supported: explicit two-parameter edit-order equivalence from matched starting checkpoints, coefficient formulas for GPRs `0x03/0x04/0x05`, or generalization to other variations/effects.
- Next, capture the same target setting via DECAY-first and LFD-first edits from a matched checkpoint. Add CPU snapshots at the callback's second host-write call if stronger dynamic register corroboration is required. Compare executed reads/writes for GPRs `0x03/0x04/0x05` to resolve recomputation versus cached re-emission.
