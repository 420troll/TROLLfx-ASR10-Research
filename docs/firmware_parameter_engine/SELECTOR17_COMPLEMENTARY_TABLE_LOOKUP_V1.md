# Original OS selector 17: unconditional complementary table lookup

## Finding

Selector `0x17` dispatches directly to `FFF978E4`, the active-table setup shared with the active branch of selector `0x0F`. It is a ROM table lookup, not an arithmetic coefficient calculator or parameter copy. It zero-extends the raw byte at `A6`, then emits the words at indices `r` and `127-r` from table `FFFBAA02`, each shifted left eight bits, to two consecutive GPR destinations read from `(A2)+`.

```text
GPR[stream[0]] = uint16(table_0xFFFBAA02[r]) << 8
GPR[stream[1]] = uint16(table_0xFFFBAA02[127-r]) << 8
```

Unlike selector `0x0F`'s entry at `FFF978DE`, selector `0x17` enters after the flag test and therefore takes the table path without testing `RAM[0x000008]`. This conclusion is about the original OS dispatch and routine only; it does not identify a shared user-facing meaning across algorithms.

## Correct firmware and handler identity

Static decoding uses the interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000` as big-endian Motorola 68000.

The selector-17 setup entry `FFF978E4..FFF978F2` flows to the shared pair routine at `FFF97900`:

```text
FFF978E4  MOVEQ    #0,D2
FFF978E6  MOVE.B   (A6),D2b
FFF978E8  ADD.W    D2w,D2w           ; first index byte offset = 2*r
FFF978EA  MOVEA.L  #0xFFFBAA02,A1
FFF978F0  BRA.W    FFF97900
FFF97900  MOVE.W   D2w,-(SP)         ; preserve first table byte offset
FFF97902  MOVE.W   (A1,D2w),D2w
FFF97906  LSL.L    #8,D2
FFF97908  MOVE.B   (A2)+,D1b
FFF9790A  JSR      FFFF8030
FFF9790E  MOVE.W   #0xFE,D2w
FFF97912  SUB.W    (SP)+,D2w         ; second index byte offset = 0xFE - 2*r
FFF97914  MOVE.W   (A1,D2w),D2w
FFF97918  LSL.L    #8,D2
FFF9791A  MOVE.B   (A2)+,D1b
FFF9791C  JSR      FFFF8030
FFF97920  RTS
```

The selector-17 setup plus common body span `FFF978E4..FFF97920` (60 bytes) hashes to `afcf5c48b28068af2fc29acf8750f088c26db66678375149eebec55c675a490e`. This contiguous hash span includes the adjacent selector-0E setup at `FFF978F4..FFF97900`; selector 0x17's `BRA.W` skips those bytes and reaches shared code at `FFF97900`. The 256-byte, 128-word table at `FFFBAA02..FFFBAB02` hashes to `fb9b4a640c185c4f5be2d43f4e12d840603c5a4b2322f8fb23142a65bda94cbf`. No explicit clamp or state-byte write occurs in this path; descriptor-level bounds are not established here.

## Existing runtime example

The private existing Batch B slot-44 Variation-1 transactions are in `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-44/slot-44-variation-1-transactions.json`, SHA-256 `9a19c7591924744250d139f150293f3b261e59bbe06ebd1a5e3ff2226f2f7c37`.

Transaction 21 is temporally associated with an `OUTPUT MIX` display transition 51→52. Dispatch 43 at cycle `1804310926` records descriptor A3=`02A59A`, `A3+8=17 72 71 00`, selector `17`, target `FFF978E4`, and A6=`02A75F`. The handler memory event at `FFF978E6` directly reads raw byte `0x43` from `02A75F`; the trace then records A1=`FFFBAA02` and a read of table word `0x5E57` at address `FFFBAA88` (`base + 2*0x43`). The first destination byte read from A2 is `0x72`.

The same trace records a stack write at cycle `1804311058`, PC `FFF97900`, to `001DF2` with value `0x0086`, followed by execution at `FFF97902`. This directly confirms that the branch reaches `MOVE.W D2,-(SP)` at `FFF97900` and saves byte offset `2*0x43` for the complementary lookup.

For the complementary entry, `127 - 0x43 = 0x3C`; the correct boot ROM table word at `FFFBAA7A` (`base + 2*0x3C`) is `0x5681`. The transaction records host requests, commits, and first DSP use matching both computed outputs:

| Destination | Raw index | ROM word | Shifted output | Runtime request / commit / first DSP use |
|---|---:|---:|---:|---|
| GPR `0x72` | `0x43` | `0x5E57` | `0x5E5700` | all `0x5E5700`, value match |
| GPR `0x71` | `0x3C` | `0x5681` | `0x568100` | all `0x568100`, value match |

The destination order is established by the descriptor prefix and first live A2 read, then confirmed by the ordered GPR requests. The second table word is confirmed from the static image and matches the observed request/commit/DSP-use value. The transaction system notes that nearby events are temporally correlated, so this does not by itself prove the panel edit caused the dispatch.

## Scope and limits

Coordinator triage reports selector `0x17` in 6 effects, 6 field labels, and 14 writes. Those counts do not establish common field meaning. The one runtime sample is an OUTPUT MIX-labelled transaction in slot 44, Variation 1; it does not establish the parameter's full display/raw domain, variation dependencies, or applicability to other effects. No sweep or new capture was run.

Selector `0x0F` begins one branch earlier at `FFF978DE`, tests the flag at address `0x000008`, and uses the same table setup only when nonzero. Selector `0x17` directly enters at `FFF978E4`, skipping that condition. Both use the `FFFBAA02` table in these entries; selector `0x0E` uses a separate table base `FFFBAB02` and must not be conflated.
