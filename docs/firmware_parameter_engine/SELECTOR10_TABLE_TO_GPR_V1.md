# Original OS selector 10: table value to one streamed GPR

## Finding

Selector `0x10` is a reusable ROM lookup transform. It reads the unsigned byte at `A6`, doubles it to form a word offset, reads a 16-bit entry from ROM table base `0xFFFBA902`, shifts that value left eight bits, consumes one GPR destination byte from `(A2)+`, calls the shared host-write helper, and returns. This entry does not interpolate, clamp, update the parameter byte, or perform a second dispatch.

```text
output = uint16(table_0xFFFBA902[raw]) << 8
```

This is the handler's exact operation. The input field's musical meaning and legal range are not established by the one representative effect trace.

## Correct OS image and handler identity

Ghidra 12.1.4 decoded the original OS 3.53 interleaved boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` with processor `68000:BE:32:default`.

The selector-10 entry body `FFF97A86..FFF97A9E` (24 bytes) hashes to `cbdab68095e763918f5fda7f30fb94b64c35506e631c45acfd0787ff96f8e2ad`:

```text
FFF97A86  MOVEQ   #0,D2
FFF97A88  MOVE.B  (A6),D2b
FFF97A8A  ADD.W   D2w,D2w
FFF97A8C  MOVEA.L #0xFFFBA902,A0
FFF97A92  MOVE.W  (A0,D2w),D2w
FFF97A96  LSL.L   #8,D2
FFF97A98  MOVE.B  (A2)+,D1b
FFF97A9A  JSR     FFFF8030
FFF97A9E  RTS
```

The handler reads one destination byte. The observed selector stream prefixes are `10 89 00 FF`, `10 8F 00 FF`, and `10 99 00 FF`; only the first byte after selector `10` is consumed by this body. No claim is made here about the meaning of the remaining stream bytes.

The table occupies the image interval `FFFBA902..FFFBAB02` (512 bytes, 256 words), SHA-256 `51b710b77d325ef283b7347367dfeef5187894e2406bd5e15883f48ac1696ce8`. The routine indexes it using the zero-extended raw byte. It contains no clamp; descriptor-level bounds remain separate.

## Representative existing runtime transaction

The private Batch A slot-11 Variation-1 transaction capture is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-a-v1/slot-11/slot-11-variation-1-transactions.json`, SHA-256 `e399b58ac6d5009c73a5510620b91de6bb9898bac3ddaab9dbac833c8b3134c0`.

The first recorded selector-10 case has `A3+8=10 89 00 FF`, dispatch target `FFF97A86`, `A6=0x02B910`, and the CPU trace reads `[A6]=0x6E`. The ROM word at `FFFBA9DE` (`FFFBA902 + 2*0x6E`) is `0x4E79`, producing `0x4E7900`. The runtime then requests GPR `0x89=0x4E7900`, commits it, and records the DSP's first use at the next frame with the same value.

Two other dispatches in the same transaction independently match the table equation:

| Raw `[A6]` | Stream destination | ROM table address / word | Output | Runtime application |
|---:|---:|---:|---:|---|
| `0x60` | `0x8F` | `FFFBA9C2` / `0x3472` | `0x347200` | Request, commit and first DSP use match |
| `0x2A` | `0x99` | `FFFBA956` / `0x05E2` | `0x05E200` | Request, commit and first DSP use match |

The repeated examples establish this lookup behavior for the three captured values and destinations. They do not establish common parameter semantics across effects.

## Coverage and limits

Coordinator triage reports selector `0x10` in 20 effects, 20 field labels, and 149 writes. Those are reuse counts, not evidence that the fields share musical meaning or a user-facing range. The existing transaction gives three independent table-to-write-to-DSP matches. No new capture or sweep was run.

Machine-readable provenance, code and table hashes, dispatch fields, and runtime examples are in [the JSON handoff](SELECTOR10_TABLE_TO_GPR_V1.json).
