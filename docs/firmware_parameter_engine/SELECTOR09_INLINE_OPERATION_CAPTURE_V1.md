# Selector 09 inline operation capture (bounded follow-up)

This supplements `SELECTOR09_INDIRECT_PARAMETER_DISPATCH_V1`. It closes the
missing inline-byte evidence for one ROM-10 Variation-1 initialization
transaction; it does not revise selector 09's limited effect scope.

## Captured transaction

The instrumented OS 3.53 emulator trace dispatches selector `0x09` at
`0x02A57C+8` to `0xFFF97A0A`. The selector handler aligns A2 and tail-jumps to
`0x02A586`; the RAM image from the same replay contains the tail instruction
and code executed at the PCs reported by that dispatch's memory trace. The
tail is a 68000 `BRA.W` from `0x02A586` to `0x02A6FE`. The 92-byte body and
return at `0x02A6FE` through `0x02A759` (including host-emitter JSR and RTS)
has SHA-256
`d388aa32689e39252dd6b0b1a48554df643ed81026cbe25b8f920db458c9d01b`.
The tail bytes hash to
`73afdee83d93575b978c4e8429a05021baaef07204974625996ef0259509fb5f`.
Payload bytes remain in the private capture; the validator checks the exact
address ranges against those hashes.

The body trace accesses the selected data context at A5=`0x02A766` and A4
`0x001488`, performs its RAM reads/writes, then enters the shared host emitter
at `0xFFF97792` with caller `0xFFF97694`. For this initialization transaction,
the ordered relevant output is one host request/commit: GPR `0x06` changes
from `0x400000` to `0xFC0000`. The first observed DSP use is frame 1393430 at
cycle 684397016, `dsp_pc=0x06`, with value match. A prior independently logged
ROM-10 run contains the same selector-09 host value and first-use match.

## Evidence boundary

This is an initialization/program-load transaction. A later panel edit in
the same replay changed the displayed `BUS1 REV AFTER CHOR` value from 25 to
26; that later edit must not be attributed to the earlier selector-09 call.
The bounded observation proves the tail target, this body's executed address
range, and one downstream GPR06 value/application. It does **not** establish
that selector 09 computes that value for every effect, that GPR06 is a
selector-09 universal output, or a reusable coefficient formula. The body
uses effect data and performs an operation sequence; generalization requires
matching captures from each distinct downstream code/data family.

## Reproduction and integrity

The source was built from the trace-instrumented `research/asr10-hall-interaction-recovery`
commit `75e9741`; the private execution used the local OS 3.53 disk and ROMs.
Private file paths, hashes, exact body bytes, full RAM and full trace are in
`/home/gamer/research/private-results/asr10-selector09-inline-stream-20261128/selector09-operation-stream-private.json`.
The private trace and RAM hashes are respectively
`e1ef6bfaec946a58f4e3b3d14edbe805c3941bd9ca969e361fb6b57ea0f36c03` and
`5c5d99633d32f92d4655fcf16941550162b67c209310767a11923aa7537ef089`.
Use the repository validator with the private files:

```sh
python3 tools/firmware_parameter_engine/validate_selector09_capture.py \
  --log /home/gamer/research/private-results/asr10-selector09-inline-stream-20261128/traced-confirm/dispatch-window.log \
  --ram /home/gamer/research/private-results/asr10-selector09-inline-stream-20261128/traced-confirm/dispatch-window.ram
```

The bounded run ended before the automated reverse edit completed (CLI exit
2 from the incomplete panel probe). The selector-09 transaction, host commit,
DSP use, and RAM dump all completed before that cutoff; this is not a full
parameter sweep or an acceptance test.
