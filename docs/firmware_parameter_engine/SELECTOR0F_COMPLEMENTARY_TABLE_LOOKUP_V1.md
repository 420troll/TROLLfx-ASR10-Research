# Original OS selector 0F: complementary ROM table lookup

## Finding

Selector `0x0F` enters a conditional complementary-table lookup at `FFF978DE`. On the active branch it reads the unsigned byte at `A6`, selects two words from the ROM table at `FFFBAA02` using indices `r` and `127-r`, shifts each word left eight bits, and emits them to two consecutive GPR destinations from the FxESP operation stream. This is a table mapper, not an arithmetic coefficient calculator or parameter-byte copy. If the flag at address `0x000008` is zero, the code branches to the shared zero-emission path at `FFF978CE`; that branch's behavior is statically visible, but this report has no selector-0F runtime example in that mode.

The one available HALL runtime invocation has raw `r=0`, targets GPR `0x78` then `0x79`, and requests `0x000000` then `0x7FFF00`, matching ROM table entries 0 and 127. This establishes one invocation only. It does not establish the corresponding user-facing parameter, legal raw/display range, or that selector `0x0F` has uniform meaning across the eight effects in the triage.

## Correct firmware provenance and exact code

Decoded from the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as big-endian Motorola 68000.

The selector-0F entry is `FFF978DE..FFF97920` (66 bytes), SHA-256 `d0695b015100d3b67e885f07fef9ef270b2f4ecb1c7c2b1d783d6f861fe90191`:

```text
FFF978DE  TST.B    (0x0008).W
FFF978E2  BEQ.S    FFF978CE          ; shared zero-output branch
FFF978E4  MOVEQ    #0,D2
FFF978E6  MOVE.B   (A6),D2b          ; unsigned raw byte r
FFF978E8  ADD.W    D2w,D2w           ; 2*r byte offset
FFF978EA  MOVEA.L  #0xFFFBAA02,A1
FFF978F0  BRA.W    FFF97900
FFF97900  MOVE.W   D2w,-(SP)         ; preserve the first byte offset
FFF97902  MOVE.W   (A1,D2w),D2w      ; table[r]
FFF97906  LSL.L    #8,D2
FFF97908  MOVE.B   (A2)+,D1b         ; destination 1
FFF9790A  JSR      FFFF8030
FFF9790E  MOVE.W   #0xFE,D2w
FFF97912  SUB.W    (SP)+,D2w         ; 0xFE - 2*r = 2*(127-r)
FFF97914  MOVE.W   (A1,D2w),D2w      ; table[127-r]
FFF97918  LSL.L    #8,D2
FFF9791A  MOVE.B   (A2)+,D1b         ; destination 2
FFF9791C  JSR      FFFF8030
FFF97920  RTS
```

The 256-byte table interval `FFFBAA02..FFFBAB02` hashes to `fb9b4a640c185c4f5be2d43f4e12d840603c5a4b2322f8fb23142a65bda94cbf`. Its entries are words indexed from 0 through 127. For raw byte `r` where the active flag branch is taken, the exact emitted pair is:

```text
GPR[stream[0]] = uint16(table[r]) << 8
GPR[stream[1]] = uint16(table[127-r]) << 8
```

There is no explicit clamp or parameter-state write in this entry. Whether upstream descriptor logic bounds `r` is not established here.

## Existing runtime execution

The existing private CPU trace `/home/gamer/research/private-results/asr10-full-factory-parameter-recovery/v5-hall-lfd-cpu-trace/lfd-edge-instruction.log` has SHA-256 `7e0724a143e8e6b7d8f0ec57fb317b78fefd8ef22b72ab4635176ea5e74df713`.

At cycles `229272014..229272114`, it records dispatch through table base `FFFF8048`, selector `0F`, target `FFF978DE`, descriptor A3 `02A4B2`, A6 `02A6EC`, and stream cursor A2 `02A4BB`. The executed instruction snapshots proceed through `FFF978DE`, `FFF978E2`, `FFF978E4..FFF978F0`, then `FFF97900..FFF9791C` and the `FFFF8030` host-write trampoline. The branch reaches `FFF97900`, which preserves the first index offset on stack before the shared complementary lookup. The executed path does not take the zero-flag branch. At `FFF978E6`, `MOVE.B (A6),D2b` leaves D2=0, so the observed raw table index is 0. The handler loads A1=`FFFBAA02`.

The first helper call consumes destination `0x78`; the second consumes `0x79`. ROM word `table[0]` at `FFFBAA02` is `0x0000`; word `table[127]` at `FFFBAB00` is `0x7FFF`. Corresponding host request records are GPR `78=000000` and GPR `79=7FFF00` at about 14.313 seconds. These outputs exactly match the decoded lookup.

The trace contains other selectors and parameter activity in the same session. This selector-0F invocation is not identified as a user parameter edit, and no causal claim is made that it was triggered by LFD or DECAY. The capture is sufficient to confirm one selector→handler→raw-index→ordered-target→table-output example only.

## Applicability and remaining evidence

Coordinator triage lists selector `0x0F` across 8 effects, 7 field labels, and 20 write events. Those counts do not prove common semantics. The runtime example is HALL context at descriptor `02A4B2`; its displayed parameter label and variation dependency are not established. No full display/raw sweep, alternate raw index, or zero-flag selector-0F invocation is included. No new capture was run.

The sibling selector-0E handler uses a similar complementary-table structure but a different table base (`FFFbab02`). Selector-0F uses `FFFbaa02`; do not transfer selector-0E table values or effect applicability to selector-0F.
