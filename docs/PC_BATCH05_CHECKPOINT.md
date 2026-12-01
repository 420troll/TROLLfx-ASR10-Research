# PC Batch 05 — production starting checkpoint

Parent: Batch 04 handoff d61cad1. Preserve all existing plugins and approved versions. Batch 04 is source-published; compilation/install/listening not yet confirmed. Reuse original ES5510 engine and common frontend.

| ROM | Effect | Existing transactions | Distinct isolated observations |
|---|---|---:|---:|
| 09 | ROT.SPKR+REV | 26 | 0 |
| 26 | EQ+DELAY LFO | 34 | 26 |
| 37 | PHASER+DDL | 28 | 20 |
| 38 | 8-VOICE CHOR | 24 | 11 |
| 39 | PITCH SHIFT | 26 | 15 |
| 40 | PITCH+DDL | 42 | 25 |
| 41 | FAST PITCHSH | 28 | 13 |
| Total | | 208 | 110 |

Research baseline 496c0dc; independent numerical research latest 408a2b3 at check. Counts require single dispatch, 1–5 commits, at least one matched DSP-use record, and deduplication by control, LCD transition and ordered writes. ROM09 evidence did not satisfy this isolation rule; existing multi-dispatch records may still be useful. Do not assume missing destinations. Research team already tasked with modulation/pitch/rate/delay and rotary. Reuse recovered EQ, gain, bus mix, delay and prior modulation families where observed bindings support them. Prioritize pitch coarse/fine and pan, modulation rate/depth/center, rotary speed/control, feedback, and sample-rate/routing semantics. Full candidate generation, per-slot source, compilation integration and listening remain outstanding. No automatic background work implied.
