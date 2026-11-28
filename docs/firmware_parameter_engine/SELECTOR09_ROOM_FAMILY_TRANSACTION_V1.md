# Selector 09: ROOM-family transaction evidence

This bounded follow-up uses an existing original OS 3.53 emulator trace for ROM-14 SMALL ROOM, Variation 1. The DECAY DEFINITION display changes 26→27 and the reverse returns 27→26. It is a single sampled transition, not a parameter sweep.

## What the trace establishes

Both directions dispatch selector `0x09` at `0x0071C2` to the same host handler `0xFFF97A0A`. In the upward transaction A3 is `0x02B754`, its observed descriptor bytes at `A3+8` are `09 00 45 FA`, and A6 context is `0x02BA1A`. The handler advances to an aligned stream entry at `0x02B75E`; CPU-visible reads at the first entry include words `0x0008` and `0x03D2`. Runtime execution then reaches the context/parser path at `0x02BB38` and `0x02BB42`.

The ordered host outputs are GPR `0x71: 0x220000→0x230000`, then GPR `0x72: 0xDE0000→0xDD0000`. They commit through `0xFFF97792` (caller `0xFFF97694`) and are first used at DSP PCs `0x06` and `0x07`, respectively, with matching values. The reverse transition restores both writes in the same order. The matched idle window has zero host requests, commits, and DSP uses.

Compared with the earlier ROM-10 selector-09 initialization example, the handler is shared but the descriptor/context differs (`09 00 45 FA` versus `09 00 60 00`), and this ROOM transaction emits two GPR outputs where the ROM-10 example emitted one. This supports a common dispatch/trampoline path feeding effect-specific operation data. It does not prove a shared coefficient formula or the reuse of one operation body.

## CPU-visible operation capture

A narrow repeat probe now closes the body-hash gap. A temporary hook in the trace-instrumented CLI called the emulator CPU memory `read()` path at selector dispatch (`PC=0x0071C2`) for this exact descriptor (`A3=0x02B754`, selector 09). It captured the 12 bytes at aligned entry `0x02B75E` before handler execution for both the 26→27 and 27→26 transactions. Both byte sequences were identical. The bounded body runs to the next descriptor at `0x02B76A`; its SHA-256 is `bdcbf57bbeccfec396605d1eff6e9a5fce4944609d9d8dc3dc9cbd27209b8c4f`. The containing 22-byte descriptor record hashes to `80ecd5913c7f3b00b7e51e7fb1b964012eb5030f9b4fe50f9b6e460e8f17bae7`.

The private bytes decode as a short call stub and its two-item GPR output list: `LEA 8(PC),A2` sets A2 to `0x02B768`; `BSR.W` branches to the observed interpreter entry `0x02BB38`; `RTS` returns; bytes at `0x02B768` are output GPR IDs `0x71,0x72`. The runtime trace reads those IDs in order, then reaches shared host preparation (`0xFFF97662`) and host emitter (`0xFFF97792`, caller `0xFFF97694`). This ties the captured record to the two ordered writes and their first DSP use. The reverse edit captures the identical body and reverses both writes.

The targeted private log SHA-256 is `85642cc683a4c48261c23c571a58b8d8916a6db58d7ededa4ee701f144ef4341`; the instrumentation source SHA-256 is `bc6bcdf8000502ffcd2b5c1d4b4f5cb8122e103f0cd2cb0a32a4fbabd815ce4f`, and instrumented CLI SHA-256 is `92af46c0d320b3ff2cd77a1bca669e11a7932ea273f0ff7787b145c530f2d151`. The base instrumentation tree was at commit `75e9741`. The capture uses the OS disk hash `335838dcf96dcec6e7fc2db4d671e2ac5075976999762beef74f472b439a98e9`, HI ROM hash `d3f4863d74b44e85de69432e1618dc9b1df7dcdefe7c79f81af2b7990e0e16eb`, and LO ROM hash `94312f142db5b307bf31fbcc9b46e54197460f691596465d24870aa579a892fc`.

The body payload remains private. The committed validator checks source file hashes, the private runtime log hash, both same-run body captures, ordered writes, first DSP use, reverse restoration, and idle baseline without publishing captured bytes. Reproduction command:

```sh
python3 tools/firmware_parameter_engine/validate_selector09_room_transaction.py \
  --transactions /home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-14/slot-14-variation-1-transactions.json \
  --discovery /home/gamer/research/private-results/asr10-resumable-discovery-20261127/factory-parameter-discovery-v1.json \
  --capture-log /home/gamer/research/private-results/asr10-selector09-room-cpu-capture-20261128-traced/slot-14-var1-decay-definition.log
```

No proprietary operation payload or ROM asset is included in the repository. This one bytecode/list record is not evidence of a parameter coefficient formula or applicability beyond this ROM-14 Variation-1 transition.
