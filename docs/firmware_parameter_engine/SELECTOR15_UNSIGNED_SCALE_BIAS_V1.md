# Original OS selector 15: unsigned scaled product with bias

## Finding

Selector `0x15` reads one destination GPR byte, an unsigned raw byte from A6, an unsigned 16-bit scale word, and a 16-bit bias word from the operation stream. It multiplies raw by scale, logically shifts right seven, adds the stream bias and one to D2's low word, shifts the 32-bit result left eight, and issues one host write. It is a fixed-point scale transform with an explicit per-operation bias, not a ROM table or raw-byte copy.

Instruction-level order:

```text
D2 = uint8(A6[0])
D2 = uint32(D2 * uint16(stream_scale))
D2 = D2 >> 7                    ; logical longword shift
D2.low16 = D2.low16 + bias      ; word operation
D2.low16 = D2.low16 + 1          ; word operation
D2 = D2 << 8                    ; longword shift
GPR[stream_destination] = D2
```

No clamp, ROM lookup, branch, or parameter-state mutation appears in this entry. Descriptor-level domains and the meaning of the bias remain unknown.

## Correct boot-ROM decode

Static source is the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as big-endian Motorola 68000.

Entry `FFF979F4..FFF97A0A` (22 bytes), SHA-256 `2c602c32717a04a742c88b57aa3c524221590ec1aa8f91eb284a66ca35f25063`:

```text
FFF979F4  MOVE.B   (A2)+,D1b         ; destination GPR index
FFF979F6  MOVEQ    #0,D2
FFF979F8  MOVE.B   (A6),D2b          ; unsigned raw byte
FFF979FA  MULU.W   (A2)+,D2          ; unsigned scale word
FFF979FC  LSR.L    #7,D2
FFF979FE  ADD.W    (A2)+,D2          ; stream bias, low-word addition
FFF97A00  ADDQ.W   #1,D2
FFF97A02  ASL.L    #8,D2
FFF97A04  JSR      FFFF8030
FFF97A08  RTS
```

## Existing runtime example

The private Batch B slot-08 Variation-1 transaction file is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-08/slot-08-variation-1-transactions.json`, SHA-256 `2bfc84b7f0374b8b8a0171c4684dadf28d4368390570129518c2222dc3794fb0`.

Dispatch at cycle `631202058` records selector `0x15`, target `FFF979F4`, descriptor A3 `02A540`, A6 `02A7CE`, and stream prefix `15 68 01 FC`. The handler's memory events confirm:

- raw byte `0x19` (25) at A6;
- destination GPR `0x68`;
- unsigned scale word `0x01FC` (508);
- bias word `0x0000`.

The captured arithmetic matches the output: `25*508=12700 (0x319C)`, logical shift right 7 gives 99 (`0x63`), adding bias zero and one gives 100 (`0x64`), then shifting left 8 yields `0x006400`. The transaction records a request for GPR `0x68=006400`, matching commit and first DSP use (`value_match=1`).

This transaction is labeled `BUS1 REVERB MIX` 25→26, but the event join is temporal correlation. The report does not claim that panel label or transition defines selector 0x15's user-facing meaning. The same transaction group contains additional later GPR writes; this handler itself makes one host call, so those later writes are not attributed here.

## Scope and limits

Coordinator triage reports selector `0x15` in one effect, two field labels, and three writes. The sample confirms only one input, scale, bias, destination, and output. Display/raw mapping, legal ranges, variation behavior, effect-wide applicability, and the semantic meaning of the bias remain unknown. No new capture or sweep was run.
