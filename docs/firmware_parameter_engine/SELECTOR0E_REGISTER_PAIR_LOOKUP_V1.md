# Original OS selector 0E: conditional register-pair lookup

## Finding

Selector `0x0E` is a conditional ROM table mapper, not a copy of the parameter byte. In the observed active-table mode, it reads one raw state byte, uses it as an index, and emits two values to the two register destinations following the selector in the FxESP stream: `table[r] << 8` and `table[127-r] << 8`. If the tested flag byte is zero, the handler initializes D2 to zero and invokes the host-write helper twice. The helper's preservation of D2 between those calls and the zero-flag runtime result have not been independently verified here. This does not identify the meaning or all valid states of the flag.

## Correct firmware provenance and decoded handler

The code image is the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000`. Do not substitute the OS floppy payload as code at this address.

The 90-byte range `FFF978C6..FFF97920` has SHA-256 `3f6a96d688f9b3834a4d017a0e17d24822fbd2b90d08a1dbb5f71f55ae336338`. Selector `0x0E` dispatches to `FFF978C6`. Relevant execution:

```text
FFF978C6  TST.B   (0x0008).W
FFF978CA  BNE.W   FFF978F4
FFF978CE  MOVEQ   #0,D2
FFF978D0  MOVE.B  (A2)+,D1b
FFF978D2  JSR     FFFF8030
FFF978D6  MOVE.B  (A2)+,D1b
FFF978D8  JSR     FFFF8030
FFF978DC  RTS
FFF978F4  MOVEQ   #0,D2
FFF978F6  MOVE.B  (A6),D2b
FFF978F8  ADD.W   D2w,D2w
FFF978FA  MOVEA.L #0xFFFBAB02,A1
FFF97900  MOVE.W  D2w,-(SP)
FFF97902  MOVE.W  (A1,D2w),D2w
FFF97906  LSL.L   #8,D2
FFF97908  MOVE.B  (A2)+,D1b
FFF9790A  JSR     FFFF8030
FFF9790E  MOVE.W  #0xFE,D2w
FFF97912  SUB.W   (SP)+,D2w
FFF97914  MOVE.W  (A1,D2w),D2w
FFF97918  LSL.L   #8,D2
FFF9791A  MOVE.B  (A2)+,D1b
FFF9791C  JSR     FFFF8030
FFF97920  RTS
```

`A6` supplies the raw byte `r`. The word offset for the first lookup is `2*r`; for the second it is `0xFE - 2*r = 2*(127-r)`. Both table words are shifted left eight bits before the host-write helper. The inline stream supplies destinations in order. The table algorithm therefore has a two-entry result per input state, with coefficients coming from ROM data rather than a computed interpolation.

## Existing runtime corroboration

The private, existing ROOM Variation 1 transaction capture is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/room-v3/slot-03/slot-03-variation-1-transactions.json`, SHA-256 `a681d982e428aaab7306530df97a8ce099c9062db01a0931f20b202205384eb6`.

One recorded invocation has `a3p8=0e7a7b00`, dispatch selector `0e`, target `fff978c6`, `A6=0x02A6E3`, and `RAM[0x02A6E3]=0x32`. At handler entry, `RAM[0x000008]=0xFF`, so the observed run takes the table path. The ROM words are independently confirmed in the correctly mapped image:

| Output | Index calculation | ROM address | ROM word | Shifted output | Runtime result |
|---|---:|---:|---:|---:|---:|
| First | `2*0x32 = 0x64` | `0xFFFBAB66` | `0x5A00` | `0x5A0000` | GPR `0x7A` request, commit and DSP use all `0x5A0000` |
| Second | `0xFE-0x64 = 0x9A` | `0xFFFBAB9C` | `0x7FFF` | `0x7FFF00` | GPR `0x7B` request, commit and DSP use all `0x7FFF00` |

The selector stream's destination bytes are `7A 7B`; the trace records requests from the handler's host-write path, followed by matching register commits and DSP-use events. This corroborates the two destinations and values for this one existing runtime sample. It does not establish the parameter name, musical meaning, full legal state domain, or applicability of the mapping to all effects carrying selector `0x0E`.

## Effect coverage and limits

The coordinator's all-effect triage reports selector `0x0E` in 38 effects, 13 field labels, and 97 writes, with GPR destinations `0x7A/0x7B`. Those are triage totals, not a claim that one semantic parameter or the same ROM table applies uniformly across all 38 effects. The locally cited runtime transaction establishes only the one invocation above. No new capture or sweep was run.

The exact bounded recovery is the active-flag table equation and one raw-state/result pair. To claim complete mappings for a field, independently establish the handler flag mode, table bytes, raw-state semantics, and selected `0x7A/0x7B` destinations for that effect/variation. The zero-flag branch is decoded but no selector-0E runtime example with `RAM[8]=0` is included here. The routine also contains a separate entry at `FFF978DE` that selects table base `0xFFFBAA02`; an existing HALL CPU trace now confirms this as a selector-0F invocation, documented separately in [the selector-0F handoff](SELECTOR0F_COMPLEMENTARY_TABLE_LOOKUP_V1.md). It remains a distinct entry and table, not part of the selector-0E runtime example above.

Machine-readable evidence and checksums are in [the JSON handoff](SELECTOR0E_REGISTER_PAIR_LOOKUP_V1.json).
