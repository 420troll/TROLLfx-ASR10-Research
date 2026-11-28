# Original OS selector 09: indirect parameter dispatch

This bounded revalidation uses the correctly mapped OS 3.53 interleaved boot ROM, not the floppy payload. It identifies the shared selector-09 trampoline and one existing runtime invocation. It does **not** recover the coefficient calculation that the trampoline tail-dispatches into.

## Static handler

Correct image: `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000`. The 34-byte range `FFF97A0A..FFF97A2B` hashes to `b60b971d4eab8fddb0c81f1fbd15fbc565a31293bdb40b95a74a7e4b4397b7fe`.

```text
FFF97A0A  MOVE.W  A2,D0w
FFF97A0C  BTST.L  #0,D0
FFF97A10  BEQ.S   FFF97A16
FFF97A12  LEA     1(A2),A2
FFF97A16  ADDQ.L  #4,SP
FFF97A18  MOVEQ   #0,D0
FFF97A1A  MOVE.B  0x63(A1),D0b
FFF97A1E  ADD.W   D0w,D0w
FFF97A20  MOVEA.W 0x2E(A1,D0w),A5
FFF97A24  ADDA.L  A1,A5
FFF97A26  MOVEA.W #0x1488,A4
FFF97A2A  JMP     (A2)
```

This routine selects an effect-relative context pointer through a signed 16-bit table entry, loads `A4=0x1488`, aligns `A2` by one byte only when its low word is odd, adjusts the stack for a tail call, then jumps through `A2`. The handler itself does not calculate or write a DSP coefficient. The operation-specific code starts at the effective `A2` target and uses the selected context at `A5`.

## Existing runtime example

The slot-10 Variation-1 trace for `BUS1 REV AFTER CHOR` shows selector `0x09` at `0xFFF97A0A`. The logged descriptor prefix is `09 00 60 00`, `A1=0x02A400`, and the parameter state pointer is `A6=0x02A779`. Memory evidence records:

- `RAM[A1+0x63] = RAM[0x02A463] = 0`, selecting table entry zero.
- `BE_U16(RAM[A1+0x2E]) = BE_U16(RAM[0x02A42E]) = 0x0366`.
- The selected pointer is `A5=0x02A400+0x0366=0x02A766`.
- `A4` is loaded with `0x1488`.
- The next correlated dispatcher snapshot records `A2=0x02A586`, `A4=0x1488`, and `A5=0x02A766`; this is consistent with the aligned tail-dispatch from the inline FxESP sequence.

The same transaction later requests GPR `0x06=0xFC0000`, commits it, and confirms the ES5510 consumes that value at frame 1,392,870. This establishes a runtime path from the selector-09 invocation to that write for this effect/variation/field sample. It does not establish the code or formula used to produce the value.

## Applicability and blocker

The assignment's all-50 triage reports 694 selector-09 transactions over 78 field labels and 38 effects. The preserved local batch-B artifact independently contains 692 selector-09 dispatch records over 37 slots under its own counting/scope basis; these totals should not be substituted for each other.

Selector `0x09` is a shared dispatch mechanism, not evidence of one shared coefficient formula. The next necessary artifact is a read-only RAM snapshot from the same slot-10 run covering the inline target beginning at `0x02A586` and selected table area around `0x02A766`. For reusable coverage across effects, capture those code/table bytes for each distinct downstream routine family. Existing logs preserve code PCs and operand reads but not all code bytes, and no matching RAM snapshot exists in the current resumable-discovery artifacts. No new capture or sweep was run for this report.

Machine-readable inputs, exact paths, hashes, runtime event values, and limitations are in [the JSON handoff](SELECTOR09_INDIRECT_PARAMETER_DISPATCH_V1.json).
