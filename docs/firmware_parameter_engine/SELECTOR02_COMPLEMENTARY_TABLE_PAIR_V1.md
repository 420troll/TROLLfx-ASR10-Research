# Original OS selector 02: complementary table pair to streamed GPRs

## Finding

Selector `0x02` targets `FFF978F4` in the correctly mapped OS 3.53 boot ROM. It is a state-dependent ROM table transform, not a raw-byte copy or the HFD selector-0A calculator. Given raw byte `r` at `A6`, it emits two 24-bit values in stream order:

```text
first  = table[r]     << 8
second = table[127-r] << 8
```

The stream chooses both destination GPRs. In the HFD capture's observed stream `02 7C 7D`, these are GPR `0x7C` followed by `0x7D`. For sampled inputs `0x12` and `0x24`, the first output varies (`0x1D0000` and `0x3D0000`) while the second output is `0x7FFF00`.

## Correct firmware source and instruction path

Static decoding used `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000`. The 44-byte handler body `FFF978F4..FFF97920` hashes to `b07e8c6210bfdac62db61073503557655c26aa0829ecf77dacb199ffca0e8ca7`.

```text
FFF978F4  MOVEQ   #0,D2
FFF978F6  MOVE.B  (A6),D2b
FFF978F8  ADD.W   D2w,D2w
FFF978FA  MOVEA.L #0xFFFBAB02,A1
FFF97900  MOVE.W  D2w,-(SP)
FFF97902  MOVE.W  (A1,D2w),D2w
FFF97906  LSL.L   #8,D2
FFF97908  MOVE.B  (A2)+,D1b
FFF9790A  JSR     FFFF8030       ; returns at FFF9790E
FFF9790E  MOVE.W  #0x00FE,D2w
FFF97912  SUB.W   (SP)+,D2w
FFF97914  MOVE.W  (A1,D2w),D2w
FFF97918  LSL.L   #8,D2
FFF9791A  MOVE.B  (A2)+,D1b
FFF9791C  JSR     FFFF8030       ; returns at FFF97920
FFF97920  RTS
```

The raw byte is zero-extended before doubling; the second word index is `0xFE - 2*r`, the same as `2*(127-r)`. The first and second host-write return PCs are therefore distinctive: `FFF9790E` and `FFF97920`.

## HFD matched capture: separate from selector 0A

The accepted HFD single-edit log is `/home/gamer/research/private-results/asr10-hfd-dispatch-cpu-20261127/final-pair/single_31_to32/single_31_to32.log`, SHA-256 `cb9fc2482e6c83d3fcecf9ecf8dbf07e73894128506d77e092a9761113b89233`. The matched no-edit log is `/home/gamer/research/private-results/asr10-hfd-dispatch-cpu-20261127/final-pair/time_matched_no_edit/time_matched_no_edit.log`, SHA-256 `82c550da8cf7b39a67b7255baa14538f9c41f04f9eaa9f53849990f2dd53c169`.

The HFD tap begins at `30.019 s` (`480890374` cycles) and completes when the display changes at `30.129 s` (`482652530` cycles). A selector-02 dispatch is captured at `30.105 s` (`482258310` cycles), between tap begin and completion, with descriptor `A3=0x02A49A`, state pointer `A6=0x02A6EA`, and inline stream `02 7C 7D`. Its first pair is GPR `0x7C=0x3D0000`, then GPR `0x7D=0x7FFF00`. The state byte at `[A6]` is `0x24`; the capture's `a6mem` window begins eight bytes before A6, so this is byte offset 8 in that printed window.

This pair is not the HFD selector-0A output. Selector 0A uses a different descriptor/state pointer (`A6=0x02A6F0`) and its HFD writes return from `FFF97A38` and `FFF97A4C`, emitting the captured GPR `0x6D/0x6C` pair. Selector 02's `0x7C/0x7D` calls return at `FFF9790E` and `FFF97920`. The stale HFD capture field `table_target=00200020` is not used for this attribution; the corrected boot-ROM target, stream bytes, callback return PCs, and values agree.

The time-matched no-edit capture has no selector-02 dispatch and no `0x7C/0x7D` host writes in the matched `30.0–30.6 s` interval. In the edit run, selector-02 pair writes occur within that interval; the first dispatch is after the tap begins but before the display transition completes. That supports an edit-run/state-refresh association and contradicts a periodic background write independent of interaction. It does **not** prove the changed HFD value directly drives selector 02: selector 02 reads a distinct state address, and the exact semantic identity of that byte is not established.

## Independent register-application sample

The existing machine-correlated HALL control transaction file is `/home/gamer/research/private-results/asr10-hall-eight-control-pilot-20261127/hall-eight-control-transactions.json`, SHA-256 `7cb9bfa4198ea46367b505e3e1a23c8299f711e344f8afa4e93fa1a2aa7edca1`. In one selector-02 dispatch, the emulator reads `[A6]=0x24`; the ROM table has:

| Output | Index | ROM table address | Word | Shifted value | Observed application |
|---|---:|---:|---:|---:|---|
| First, target `0x7C` | `2*0x24 = 0x48` | `0xFFFBAB4A` | `0x3D00` | `0x3D0000` | Request/commit at cycle `447503024`, frame `904348`; DSP first use at cycle `447503110`, frame `904349`; values match |
| Second, target `0x7D` | `0xFE-0x48 = 0xB6` | `0xFFFBABB8` | `0x7FFF` | `0x7FFF00` | Request/commit at cycle `447504422`, frame `904351`; DSP first use at cycle `447504740`, frame `904352`; values match |

The capture also records the distinct input `r=0x12`, for which table entries at `0xFFFBAB26` and `0xFFFBABDC` yield `0x1D0000` and `0x7FFF00`. Thus the first output changes with the state byte while the second happens to remain saturated for these two samples; no full-domain claim is made.

## Bounded interpretation and limits

Selector 02 is a genuine parameter/state-dependent lookup: the first result changes with its raw byte, and both outputs are confirmed applied in the independent transaction trace. Within the HFD matched pair, it is present only in the edit run's matched interval, but timing and the distinct A6 address do not establish that it is an HFD coefficient calculation. It is best described as an edit-run-associated state/program refresh whose semantic dependency remains unidentified.

This finding is bounded to the displayed handler, table and captured samples. It does not establish the user-facing name or legal range of the selector-02 byte, all ROM table entries, or uniform semantics for all effects using selector 02. No new emulator capture or sweep was run. The 0A and 02 outputs remain separate: GPR `0x6D/0x6C` versus `0x7C/0x7D`.

Machine-readable provenance, timings, hashes and outputs are in [the JSON handoff](SELECTOR02_COMPLEMENTARY_TABLE_PAIR_V1.json).
