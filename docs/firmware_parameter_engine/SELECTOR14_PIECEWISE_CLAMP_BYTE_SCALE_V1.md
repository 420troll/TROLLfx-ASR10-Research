# Original OS selector 14: paired-state clamp and byte-pair scale

## Finding

Selector `0x14` reads two adjacent raw bytes from A6. It converts the second byte into a symmetric upper bound around 63/64, clamps the first byte to that bound, multiplies the selected value by `0x0202`, and writes the result to one streamed GPR. This is a two-state arithmetic/bit-pattern transform, not a ROM lookup or direct copy.

For byte `v = uint8(A6+1)`, the bound computed by the handler is:

```text
limit = 128 - 2*(64-v),      if v < 64
limit = 128 - 2*(v-63),      if v >= 64
selected = min(uint8(A6), limit)
output16 = selected * 0x0202
```

The first expression is equivalent to `128 - 2*abs(v-64)` below 64; the second includes the routine's `ADDQ #1` on the nonnegative branch. The emitted value is in D2 after the 16-bit unsigned multiply. The handler contains no table lookup, no explicit display-range clamp, and no state write. The values in these equations reflect the instruction sequence; the parameter meanings and legal domains are not established.

## Correct boot-ROM decode

The static source is the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as big-endian Motorola 68000.

Entry `FFF97B10..FFF97B40` (48 bytes), SHA-256 `aa98ea529081f2e9d077efe5632cc693c50b19a99daab11631831053db08b97b`:

```text
FFF97B10  MOVEQ    #0,D0
FFF97B12  MOVE.B   (1,A6),D0b       ; v
FFF97B16  SUB.W    #0x0040,D0
FFF97B1A  BPL.S    FFF97B20
FFF97B1C  NEG.W    D0               ; below 64: 64-v
FFF97B1E  BRA.S    FFF97B22
FFF97B20  ADDQ.W   #1,D0            ; 64 and above: v-63
FFF97B22  ADD.W    D0,D0            ; double distance
FFF97B24  NEG.W    D0
FFF97B26  ADD.W    #0x0080,D0       ; threshold/bound
FFF97B2A  MOVEQ    #0,D2
FFF97B2C  MOVE.B   (A6),D2b         ; candidate byte
FFF97B2E  CMP.W    D0,D2
FFF97B30  BLE.S    FFF97B34         ; candidate <= bound: keep it
FFF97B32  MOVE.W   D0,D2            ; otherwise clamp to bound
FFF97B34  MULU.W   #0x0202,D2
FFF97B38  MOVE.B   (A2)+,D1b         ; one destination GPR
FFF97B3A  JSR      FFFF8030
FFF97B3E  RTS
```

The `BLE` branch skips the replacement when the candidate is already within the computed bound. The `MULU.W` expands the selected 0..bound value into the repeating two-byte coefficient pattern (for example, `25 * 0x0202 = 0x3232`). No third field or register write is produced by this entry.

## Existing runtime example

The private Batch B slot-08 Variation-1 transaction file is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-08/slot-08-variation-1-transactions.json`, SHA-256 `2bfc84b7f0374b8b8a0171c4684dadf28d4368390570129518c2222dc3794fb0`.

Dispatch at cycle `631216710` records selector `0x14`, target `FFF97B10`, descriptor A3 `02A530`, and A6 `02A7CD`. The captured handler reads `v=0x19` from `A6+1` and candidate `0x19` from A6; the code immediates are `0x40`, `0x80`, and `0x0202`. For `v=25`, the bound is `128 - 2*(64-25) = 50`; candidate 25 is retained; the resulting product is `25*0x0202 = 0x3232`.

The handler reads destination GPR `0x8D`; its host request is `0x003232`, followed by a matching register commit and first DSP use (`value_match=1`). This confirms one executed output. The same transaction group also contains later writes to other GPRs; this report attributes only the single write implemented by selector 0x14's decoded callback.

The panel action in this transaction is labeled `BUS1 REVERB MIX` 25→26. The transaction framework establishes temporal grouping, not causal identity or user-facing meaning for selector 0x14.

## Scope and limits

Coordinator triage reports selector `0x14` in one effect, two field labels, and three writes. This sample establishes one input/output case and the decoded two-byte interaction. It does not establish display conversion, legal raw domains, variation behavior, or whether the two input bytes represent the same named control across contexts. No new capture or sweep was run.
