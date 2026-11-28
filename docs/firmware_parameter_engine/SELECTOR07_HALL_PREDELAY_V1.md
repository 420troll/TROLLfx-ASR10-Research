# Selector 07: HALL pre-delay coefficient packing (bounded)

## Result

The captured HALL Variation 1 selector-07 stream contains two ordered invocations of the same ROM handler, `0xFFF979CC`. The handler is a generic destination/coefficient transform. For each invocation it reads the current 16-bit edit value from `(A6)`, multiplies it by `0x1E` (signed `MULS.W`), reads a destination byte and a 16-bit stream offset, adds the offset and then one, shifts the long result left by eight, and calls the common host-write routine at `0xFFFF8030`.

For the observed HALL pre-delay stream, its two records are:

| Order | Destination | Offset | Display/raw input 30 | Input 31 | Runtime-confirmed write |
|---|---:|---:|---:|---:|---|
| 1 | GPR `0x01` | `0x4A67` | `(30*30 + 0x4A67 + 1)<<8 = 0x4DEC00` | `0x4E0A00` | yes |
| 2 | GPR `0x08` | `0x8501` | `(30*30 + 0x8501 + 1)<<8 = 0x888600` | `0x88A400` | yes |

Thus GPR `0x08` is not a separate unknown coefficient calculator in this case: it uses the same selector-07 transform with its own stream destination and offset. Both entries are applied in order. The capture’s actual dispatcher/handler trace and DSP-use records show the same values for the initial state, the normal panel edit 30→31, and the reverse edit 31→30.

## Evidence and limits

- Original image: private interleaved boot ROM mapped at `0xFFF80000`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`.
- Selector dispatch is observed at PC `0x000071C2`; table base `0xFFFF8048`; selector `0x07` resolves to `0xFFF979CC`.
- Handler instructions at `0xFFF979CC..0xFFF979DE`: `MOVE.W (A6),D2; MULS.W #$1E,D2; MOVE.B (A2)+,D1; ADD.W (A2)+,D2; ADDQ.W #1,D2; ASL.L #8,D2; JSR $8030; RTS`.
- Runtime trace log (private, not redistributed): `/home/gamer/research/private-results/asr10-selector07-bounded-trace-20261128/run-03/selector07-bounded.log`, SHA-256 `93303ab7b36a23945c4cadb148a33d404d1e08e0e53c73344b03aab6056fd0c7`.
- The trace begins at the normal HALL Var1 `PRE-DELAY TIME=30` UI state. Its selector-07 dispatcher invocation executes the handler; the panel pilot then edits to 31 and back to 30. This is a matched normal original-OS runtime trace, not an independently injected direct-call experiment.
- Captured outputs: initial dispatch 11 writes GPR01=`4DEC00`, GPR08=`888600`; up dispatch 14 writes `4E0A00`, `88A400`; down dispatch 15 restores `4DEC00`, `888600`. The same trace contains corresponding DSP-use confirmations with `value_match=1`.
- The private RAM descriptor snapshot cited by the existing variation-1 handler map records the selector argument bytes `01 4A 67 07 08 85 01 00 FF`, supporting the two ordered destination/offset records and terminator. Snapshot SHA-256 `310d0eef3d05b2c8e2cfee14e45e9b88561f5ea0d32d80c4ba72ade85b54908e` (private; not redistributed).
- Existing machine-map metadata and original transition capture are summarized in `/home/gamer/research/private-results/asr10-hall-es5510-pipeline-map/variation1_detune_predelay_handler_write_map.json`; no payload is copied here.

This establishes the exact handler operation and both stream records for this HALL Var1 capture, and verifies its outputs at raw/display values 30 and 31 in both directions. It does **not** validate the full 0–500 domain, other variations, other algorithms, overflow behavior at range extremes, audio fidelity, or that every effect using selector 07 has the same stream semantics. No separate synthetic direct-handler call was performed; the normal selector dispatcher reaches the handler twice through the descriptor’s ordered operation stream.

## Reproduction checks

```sh
sha256sum /home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin
sha256sum /home/gamer/research/private-results/asr10-selector07-bounded-trace-20261128/run-03/selector07-bounded.log
rg -n 'selector=07|pc=fff979cc|PRE-DELAY TIME=|reg=01|reg=08|DSP_USE.*reg=(01|08)' \
  /home/gamer/research/private-results/asr10-selector07-bounded-trace-20261128/run-03/selector07-bounded.log
```

The private image and capture remain local; this report contains only addresses, operation semantics, values and hashes.
