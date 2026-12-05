# ROM17 DECAY TIME callback live trace — 2026-12-05

A targeted original OS trace for ROM17 variation 1 at the factory display `DECAY TIME=0.71` confirms the callback at `FFF9787C`. The raw byte at `A6=FFFA36B6` is `1B`; `SWAP D2` makes `001B0000`; the byte at `A2=FFFA349B` is destination `6E`; the ordered host write is `GPR 6E <- 1B0000`. The callback body performs no lookup-table read, so there is no CPU-side decay table pointer in this path. Exact cycles, full live registers, instruction words, source hashes and limitations are in [`decay-time-callback-live-trace-2026-12-05.json`](../research/evidence/rom17/decay-time-callback-live-trace-2026-12-05.json).

This resolves the callback-side pointer question for the captured state. It does not establish a distinct ES5510 program/data table pointer at DSP PC `05`; that target remains unresolved if the earlier request meant the DSP-side path.
