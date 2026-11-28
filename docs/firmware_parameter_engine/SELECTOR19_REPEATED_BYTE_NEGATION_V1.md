# Original OS selector 19: repeated-byte negation

## Finding

Selector `0x19` enters `FFF9789C` in the correctly mapped OS 3.53 boot ROM. The handler reads the byte at `A6` three times into successive byte positions of `D2`, negates the resulting 24-bit repeated-byte value, consumes one target GPR byte from `(A2)+`, and calls the shared host-write helper. This is a reusable arithmetic transform, not a lookup or a trampoline:

```text
v = raw * 0x010101
output24 = (-v) & 0xFFFFFF
```

The exact raw input domain and musical meaning of each use are not established here.

## Correct firmware identity

Static decode used `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000`. The 18-byte entry body `FFF9789C..FFF978AE` hashes to `bd7bf624a26927de8d741ec7069a84f81299d31b4ae667c4fe1f02debccb8a65`:

```text
FFF9789C  MOVE.B  (A6),D2b
FFF9789E  ASL.L   #8,D2
FFF978A0  MOVE.B  (A6),D2b
FFF978A2  ASL.L   #8,D2
FFF978A4  MOVE.B  (A6),D2b
FFF978A6  NEG.L   D2
FFF978A8  MOVE.B  (A2)+,D1b
FFF978AA  JSR     FFFF8030
FFF978AE  RTS
```

The two shifts and three byte loads leave the raw byte replicated in the low three bytes before `NEG.L`; any remaining top-byte context is outside the host's low-24-bit payload. No table, clamp, parameter write, or second target is present in this entry.

## Existing runtime sample

The private slot-38 Variation-1 transaction capture is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-a-v1/slot-38/slot-38-variation-1-transactions.json`, SHA-256 `212a5537065d63767a59b65a73f6c570bc5338189aa9aa171b43e5a55122f836`.

One dispatch records `A3+8=19 8A 00 FF`, target `FFF9789C`, and `A6=0x02A65F`. The CPU memory event at the handler reads `[A6]=0x11`. The streamed destination byte is `0x8A`. Replicating raw `0x11` gives `0x111111`; negating and keeping the low 24 bits gives `0xEEEEEF`. The same transaction records the GPR `0x8A` request, commit, and DSP use all at `0xEEEEEF` (first use at frame `2,771,833`).

This is a direct runtime match for one raw input and destination. Other selector-19 rows in the same artifact are consistent with the formula, but no full-domain or effect-wide semantic claim is made.

## Applicability and limits

Coordinator triage reports selector `0x19` in 13 effects, 13 field labels, and 83 write occurrences. This indicates reuse of the handler only. The descriptor prefix observed in the sample contains a selector, one consumed target byte, and trailing bytes that this entry does not consume; their meaning belongs to subsequent stream processing and is not assigned here. No new capture or sweep was run.

Machine-readable provenance, code identity, formula, and the runtime sample are in [the JSON handoff](SELECTOR19_REPEATED_BYTE_NEGATION_V1.json).
