# Original OS selector 16: raw-byte broadcast to a GPR

## Finding

Selector `0x16` is a small byte-packing transform, not a table lookup or parameter copy. It reads the unsigned raw byte at `A6`, copies that byte into the low byte of D2 three times while shifting the longword left by eight between copies, consumes one destination byte from `(A2)+`, and writes the resulting 24-bit value through `FFFF8030`.

```text
GPR[*(A2)+] = r * 0x010101, where r = uint8(*(A6))
```

The repeated low-byte loads make the final 24-bit value independent of the initial upper bits in D2. There is no lookup, clamp, parameter-state write, or additional dispatch in the 18-byte entry. The routine itself does not establish the field's display range or semantics.

## Correct firmware provenance and decoded entry

The code is decoded from the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as Motorola 68000 big-endian.

Entry `FFF9788A..FFF9789C` (18 bytes), SHA-256 `fd18d9730fb72753786b2b19f88d732b88bc18df14cc1b1320cc55439cad8715`:

```text
FFF9788A  MOVE.B   (A6),D2b
FFF9788C  ASL.L    #8,D2
FFF9788E  MOVE.B   (A6),D2b
FFF97890  ASL.L    #8,D2
FFF97892  MOVE.B   (A6),D2b
FFF97894  MOVE.B   (A2)+,D1b
FFF97896  JSR      FFFF8030
FFF9789A  RTS
```

The three low-byte insertions and two shifts yield the byte repeated across the 24-bit coefficient. The entry consumes only one GPR destination byte. It contains no effect-specific branch or ROM table reference.

## Existing runtime match

The existing private Batch B slot-08 Variation-1 transaction file is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-08/slot-08-variation-1-transactions.json`, SHA-256 `2bfc84b7f0374b8b8a0171c4684dadf28d4368390570129518c2222dc3794fb0`.

The captured panel action was `BUS1 REVERB MIX` display 25→26. Inside its temporal transaction window, dispatch at cycle `631223248` records selector `16`, target `FFF9788A`, A3 `02A58A`, A6 `02A7D1`, and stream prefix `16 88 00 FF`. The handler memory events show a byte read of `0x7F` from `02A7D1` three times at PCs `FFF9788A`, `FFF9788E`, and `FFF97892`; it consumes destination `0x88` at `FFF97894`.

The same captured transaction records host request GPR `0x88=0x7F7F7F`, register commit to that value, and first DSP use at the next frame with `value_match=1`. Thus the existing runtime sample independently corroborates the static byte-broadcast transform through executed-register application. The edit label and dispatch are temporally correlated by the transaction framework; that correlation alone does not prove the panel change caused every event in the window.

## Scope and limits

The current all-effect triage reports selector `0x16` in 7 effects, 5 field labels, and 14 writes. These are occurrence counts only; they do not establish shared parameter meaning or range. The one runtime example is a BUS1 REVERB MIX-labelled transaction in slot 08, Variation 1. No full range sweep or additional selector-16 runtime sample was performed. The handler accepts an 8-bit input without an explicit clamp, but descriptor-level restrictions and raw-to-display mapping remain outside this evidence.
