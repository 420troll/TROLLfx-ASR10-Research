# Selector 09: ROOM-family transaction evidence

This bounded follow-up uses an existing original OS 3.53 emulator trace for ROM-14 SMALL ROOM, Variation 1. The DECAY DEFINITION display changes 26→27 and the reverse returns 27→26. It is a single sampled transition, not a parameter sweep.

## What the trace establishes

Both directions dispatch selector `0x09` at `0x0071C2` to the same host handler `0xFFF97A0A`. In the upward transaction A3 is `0x02B754`, its observed descriptor bytes at `A3+8` are `09 00 45 FA`, and A6 context is `0x02BA1A`. The handler advances to an aligned stream entry at `0x02B75E`; CPU-visible reads at the first entry include words `0x0008` and `0x03D2`. Runtime execution then reaches the context/parser path at `0x02BB38` and `0x02BB42`.

The ordered host outputs are GPR `0x71: 0x220000→0x230000`, then GPR `0x72: 0xDE0000→0xDD0000`. They commit through `0xFFF97792` (caller `0xFFF97694`) and are first used at DSP PCs `0x06` and `0x07`, respectively, with matching values. The reverse transition restores both writes in the same order. The matched idle window has zero host requests, commits, and DSP uses.

Compared with the earlier ROM-10 selector-09 initialization example, the handler is shared but the descriptor/context differs (`09 00 45 FA` versus `09 00 60 00`), and this ROOM transaction emits two GPR outputs where the ROM-10 example emitted one. This supports a common dispatch/trampoline path feeding effect-specific operation data. It does not prove a shared coefficient formula or the reuse of one operation body.

## Operation-body hash gap

The existing ROOM trace does not retain the complete operation-body bytes, so this report deliberately sets `operation_body_sha256` to null. The available flat `--dump-ram` snapshots are documented as disagreeing with CPU-mapped reads at nominal addresses; they cannot safely be hashed as the operation body. A same-execution CPU-visible capture at the operation entry is the minimum missing evidence for a body hash and full interpreter-call sequence.

The machine-readable artifact records source file hashes and the exact dispatch, partial stream reads, ordered writes, first DSP use, reverse transition, and idle baseline. Run its validator with the private transaction and compact discovery JSON files:

```sh
python3 tools/firmware_parameter_engine/validate_selector09_room_transaction.py \
  --transactions /home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-14/slot-14-variation-1-transactions.json \
  --discovery /home/gamer/research/private-results/asr10-resumable-discovery-20261127/factory-parameter-discovery-v1.json
```

No proprietary operation payload or ROM asset is included in the repository.
