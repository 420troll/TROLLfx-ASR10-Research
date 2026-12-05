# ROM04/ROM05 secondary bus impulse evidence — 2026-12-04

Evidence was read from the existing 50-slot isolated impulse classification; no new capture was run. Physical input mapping is BUS1→SER0 and BUS2→SER2, with stereo output on SER1.

For variation 1, independently injected simultaneous stereo impulses on SER2/BUS2 produce a processed delayed response at SER1 in both ROM04 Dual Delays and ROM05 44 kHz Delays:

| Effect | SER2/BUS2 later peak | Maximum tail-window RMS L/R | Representative active tail window | SER0/BUS1 later peak | SER0/BUS1 maximum tail RMS L/R |
|---|---:|---:|---|---:|---:|
| ROM04 | 5,173 PCM | 15.33 / 60.90 PCM | 0.05–0.25 s | 5,443 PCM | 32.84 / 32.27 PCM |
| ROM05 | 940 PCM | 11.77 / 11.77 PCM | 0.05–0.25 s | 3,963 PCM | 25.24 / 24.81 PCM |

SER3/BUS3 was impulse-suppressed at the tested level for both variation-1 packages. This does not establish that the path is disconnected or unused for other signals. These measurements confirm that the secondary BUS2/SER2 input contributes delayed processing at the stereo output; they do not establish internal summing coefficients, gain law, complete topology, or variation consistency.

Machine-readable original results remain in [`serial-routing-impulse-classification.json`](../research/evidence/serial-routing-impulse-classification.json), with per-effect summaries in [`ROM04 routing evidence`](../research/evidence/rom04/routing.json) and [`ROM05 routing evidence`](../research/evidence/rom05/routing.json). Source pin for this review: research commit `e0f78659d557749f36ca2da3e2c928495f8c4df5`.
