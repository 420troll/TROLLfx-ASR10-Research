# Original OS selector 18: signed scale with streamed word bias

## Finding

Selector `0x18` enters at `FFF979E0`. The entry reads a 16-bit word from A6, multiplies it by signed immediate `0x2C` (44), consumes one GPR destination byte and then one 16-bit stream bias, adds that bias to the low word, increments the low word by one, shifts the 32-bit result left eight, and calls the host-write helper. It is a small arithmetic transform with a per-operation stream bias, not a table lookup or raw parameter copy.

For the observed positive sample, raw `0x015E`, stream bias `0`, and destination GPR `0x0B` produce `(350*44 + 0 + 1)<<8 = 0x3C2900`. The actual instructions use a signed 16-bit multiply followed by 16-bit add/addq operations and a 32-bit shift; the report does not generalize a simplified equation beyond the observed range or assume descriptor-level legal values.

## Correct boot-ROM decode

Static source is the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as big-endian Motorola 68000.

Entry `FFF979E0..FFF979F4` (20 bytes), SHA-256 `185483a05bc63adc08078ddb0e36f603366fb964a454980c42530e4d00b9ffa9`:

```text
FFF979E0  MOVE.W   (A6),D2
FFF979E2  MULS.W   #0x002C,D2
FFF979E6  MOVE.B   (A2)+,D1b       ; destination GPR
FFF979E8  ADD.W    (A2)+,D2        ; 16-bit stream bias
FFF979EA  ADDQ.W   #1,D2
FFF979EC  ASL.L    #8,D2
FFF979EE  JSR      FFFF8030
FFF979F2  RTS
```

The entry has no explicit clamp, ROM lookup, dispatch branch or write to the input state. `MULS.W` makes the scale operation signed. The following word addition and increment operate on the low word of D2 before the longword shift. Descriptor-level raw limits and semantic interpretation of the bias remain unverified.

## Existing runtime correlation

The private Batch A slot-05 Variation-1 transaction file is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-a-v1/slot-05/slot-05-variation-1-transactions.json`, SHA-256 `7fb7201e5a4ad0da3d1f18afdc264d7cbdddfb002aafb78aa79a73a7e73c3f35`.

Within a transaction labeled `BUS1 DELAY MIX` display 25→26, dispatch at cycle `551684966` records selector `18`, target `FFF979E0`, A3 `02A4C0`, A6 `02A5B4`, and operation prefix `18 0B 00 00`. The detailed memory events show:

- `FFF979E0` reads word `0x015E` at `02A5B4`.
- `FFF979E2` reads scale immediate `0x002C`.
- `FFF979E6` consumes destination `0x0B` from `02A4C9`.
- `FFF979E8` consumes bias word `0x0000` from `02A4CA`.
- The host request is GPR `0x0B=0x3C2900`; register commit and next-frame DSP use match that value.

The panel label and dispatch are temporally grouped by the existing transaction method. This one sample does not prove the panel edit caused the dispatch, identify the underlying field represented by the A6 word, or establish applicability to other effects.

## Scope and limits

Coordinator triage lists selector `0x18` in 2 effects, 6 field labels, and 15 writes. Those counts do not establish uniform semantics. Only one runtime sample has been correlated here. The input is 16-bit and the multiply is signed, but no legal range, display conversion, variation dependency, or broader output mapping is established. No new capture or sweep was performed.
