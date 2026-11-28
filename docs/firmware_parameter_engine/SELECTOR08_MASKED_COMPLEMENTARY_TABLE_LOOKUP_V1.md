# Original OS selector 08: masked complementary table lookup

## Finding

Selector `0x08` prepares a table index from the unsigned byte at A6 using addition and a bit mask, then enters the shared complementary-table output routine. The mapping is:

```text
i = (uint8(raw_A6) + 0x80) & 0xFE
GPR[stream[0]] = uint16(table_0xFFFBAA02[i / 2]) << 8
GPR[stream[1]] = uint16(table_0xFFFBAA02[(0xFE - i) / 2]) << 8
```

The routine masks to an even byte offset; it does not clamp. The second lookup uses the complementary even offset `0xFE-i`. This is an indexed ROM table mapper, not a direct copy, coefficient interpolation, or an independent coefficient formula. No parameter name or musical semantics are inferred here.

## Correct boot-ROM decode

Static code is from the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as big-endian Motorola 68000.

Selector setup `FFF978B0..FFF978C6` (22 bytes), SHA-256 `99ba64268ca2358c3d1b54e2e15c0a058285b7d4833f9a7e49320c73698ff35a`:

```text
FFF978B0  MOVEQ    #0,D2
FFF978B2  MOVE.B   (A6),D2b
FFF978B4  ADD.W    #0x0080,D2
FFF978B8  AND.W    #0x00FE,D2
FFF978BC  MOVEA.L  #0xFFFBAA02,A1
FFF978C2  BRA.W    FFF97900
```

The shared pair path starts at `FFF97900` and saves the first byte offset before the complementary lookup:

```text
FFF97900  MOVE.W   D2w,-(SP)
FFF97902  MOVE.W   (A1,D2w),D2w
FFF97906  LSL.L    #8,D2
FFF97908  MOVE.B   (A2)+,D1b
FFF9790A  JSR      FFFF8030
FFF9790E  MOVE.W   #0x00FE,D2w
FFF97912  SUB.W    (SP)+,D2w
FFF97914  MOVE.W   (A1,D2w),D2w
FFF97918  LSL.L    #8,D2
FFF9791A  MOVE.B   (A2)+,D1b
FFF9791C  JSR      FFFF8030
FFF97920  RTS
```

The setup range hashes to `99ba64268ca2358c3d1b54e2e15c0a058285b7d4833f9a7e49320c73698ff35a`; shared output range `FFF97900..FFF97920` (32 bytes) hashes to `b7c45cb3d17e65273486d62c6652e6582a971ffe35905d04eb4977d2f85b3d81`. The shared 256-byte table `FFFBAA02..FFFBAB02` hashes to `fb9b4a640c185c4f5be2d43f4e12d840603c5a4b2322f8fb23142a65bda94cbf`.

## Existing runtime sample

The private Batch A slot-25 Variation-1 transaction file is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-a-v1/slot-25/slot-25-variation-1-transactions.json`, SHA-256 `3f7287c6bfec9f2b90186c0e169d8c87b94acc1c4c884aa816318004afd9e426`.

The dispatch is selector `08`, target `FFF978B0`, descriptor A3 `02A502`, A6 `02A74A`, and stream prefix `08 08 00 00`. The handler directly reads raw `0x00`, immediate `0x0080`, and mask `0x00FE`, then a captured memory write at PC `FFF97900` pushes index `0x0080`. The first table read at `FFF97902` uses address `FFFBAA82`, word `0x5B11`; the first streamed destination is GPR `0x08`.

For the second lookup, `0xFE - 0x80 = 0x7E`; the word at `FFFBAA80` in the same correct boot ROM is `0x59F2`. The transaction records ordered host requests, commits, and first DSP uses matching `GPR 0x08=0x5B1100` and `GPR 0x00=0x59F200`. The capture directly logs the first table read; the second table word is independently read from the hashed ROM image and its shifted value matches the runtime request/commit/DSP-use record.

The panel transaction is labeled `BUS1 MIX` 25→26 and temporally overlaps this initialization/runtime stream. The label does not establish that this selector is the BUS1 MIX edit calculation.

## Scope and limits

Coordinator triage lists selector `0x08` in one effect, two field labels, and eight write events. This single input example verifies the index mask and both output values for raw zero only. It does not establish a display range, legal raw domain, field meaning, variation dependency, or generality beyond the observed invocation. No new capture or sweep was run.
