# Original OS selector 0D: offset-scaled signed coefficient

## Finding

Selector `0x0D` enters at `FFF97A74`. It reads one destination GPR byte from the FxESP stream, zero-extends the raw byte at A6, adds 8, multiplies by the next stream word as a signed 16-bit value, arithmetic-shifts the 32-bit product right by 5, and writes one result. This is a fixed-point scale transform, not a table, bitfield copy, or nested dispatch.

```text
result = ASR32((uint8(raw_A6) + 8) * int16(stream_scale), 5)
GPR[stream_target] = result
```

This compact formula describes the observed positive intermediate sample. The decoded operation uses 16-bit arithmetic inputs, signed multiplication and a 32-bit arithmetic shift; no explicit clamp or raw-state mutation appears in the handler. Descriptor-level legal limits are not established.

## Correct boot-ROM decode

The static source is the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as big-endian Motorola 68000.

Entry `FFF97A74..FFF97A86` (18 bytes), SHA-256 `55356e275b2c94e0c946ce3eab6dfb1d094b6efdb0e27b363fcea63acc59691b`:

```text
FFF97A74  MOVE.B   (A2)+,D1b       ; output GPR index
FFF97A76  MOVEQ    #0,D2
FFF97A78  MOVE.B   (A6),D2b        ; unsigned raw byte
FFF97A7A  ADDQ.W   #8,D2
FFF97A7C  MULS.W   (A2)+,D2        ; signed stream scale
FFF97A7E  ASR.L    #5,D2
FFF97A80  JSR      FFFF8030
FFF97A84  RTS
```

No lookup table or extra register destination is used by this entry. The byte at A6 is zero-extended before the offset; the multiplier is interpreted as signed by `MULS.W`. The output scaling is defined by the instruction sequence, while the parameter meaning and any descriptor-level range remain unknown.

## Existing runtime example

The private Batch B slot-06 Variation-1 transaction file is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-06/slot-06-variation-1-transactions.json`, SHA-256 `7ed35032cc75cd37548bba44c86ba0fcfa7fc539e1f2f5f9fbdc440a88261dbc`.

The panel event is labeled `BUS1 REV AFTER CHOR` display 25→26; that association is temporal and not a causal proof. Dispatch at cycle `578400418` records selector `0D`, target `FFF97A74`, A3 `02A52E`, A6 `02A78B`, and stream prefix `0D 90 07 F7`. The handler's memory events confirm raw byte `0x18` at A6, destination `0x90`, and multiplier `0x07F7` at the next stream word.

The arithmetic is `(0x18 + 8) * 0x07F7 = 32 * 2039 = 65248 (0xFEE0)`; arithmetic shift right 5 yields `0x07F7`. The transaction records GPR `0x90` host request `0x0007F7`, a matching register commit, and first DSP use with `value_match=1`. This is one independently verified input/output example.

The same event group contains later host requests for GPR 0x91 and 0x92, but this handler has one host-helper call followed by RTS. Those later writes are not attributed to selector 0x0D by this report.

## Scope and limits

Coordinator triage reports selector `0x0D` in 3 effects, 4 field labels, and 9 writes. The sample is in slot 06 Variation 1 and is temporally grouped with a `BUS1 REV AFTER CHOR` display transition. The meaning of that field, output units, display/raw mapping, variation dependencies, and cross-effect applicability are not established. No additional capture or sweep was run.
