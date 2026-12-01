# All-50 PC production roadmap — 2026-12-01

User direction: continue batch production ahead of listening tests; user verifies behind development. Do not make listening approval or full-domain firmware research a prerequisite for developing the next batch. Preserve accepted builds and distinct versions. Do not infer Force approval from PC approval.

## Slot accounting

| Stage | ROMs | Count | Cumulative | Status |
|---|---|---:|---:|---|
| Earlier standalone | 07,08,10,35,42 | 5 | 5 | Source published; mixed listening status |
| 01 | 06,25,33,34,36 | 5 | 10 | Earlier listening reports; ROM25 V0.3 approved |
| 02 | 14,15,16,18,19 | 5 | 15 | User listening-approved, B1/B2 not individually confirmed |
| 03 | 20,21,22,23,24 | 5 | 20 | Source and build handoff published; installation/listening not yet confirmed |
| 04 | 28,29,30,43,44,45,46,47,48,49 | 10 | 30 | Shared gain/threshold tables published; transaction audit complete; individual mappings and builds pending |
| 05 | 09,26,37,38,39,40,41 | 7 | 37 | Planned: rotary, delay LFO, modulation, pitch |
| 06 | 11,12,13,27,31,32 | 6 | 43 | Planned: distortion, guitar combination, speaker cabinet |
| 07 | 01,02,03,04,05,17,50 | 7 | 50 | Planned: earlier Force effects on Windows, remaining reverb/delay and Van der Pol |

All 50 slot IDs occur exactly once. Seven numbered batches plus five earlier standalone effects. Four numbered batches remain, including 04. Batch grouping is a proposed production plan; split a batch if actual asset compatibility or routing requires it. Preserve approved Force releases; do not replace them. Check actual per-slot package identity, sample rate and active program length instead of assuming the displayed effect name establishes the runtime rate.

## Batch 04 checkpoint

Branch chatgpt/pc-batch-04; parent Batch 03 feedback checkpoint 8469727. Shared level coefficient header 9425978. Source research baseline 0f0953e, nonlinear gain research db1498b and signed gain/threshold research 338a7ee.

Reviewed 396 transaction records; extracted 258 distinct isolated transaction records across all ten targets:
- Guitar ROM28–30: 140 records, 110 isolated distinct; 1e91021.
- Dynamics ROM43–46: 146 records, 90 isolated distinct; cf77287.
- Ducker/filter ROM47–49: 110 records, 58 isolated distinct; a72083f.

These audits retain inventory, four variation LCD defaults where available, ordered writes, selector and provenance. They do not prove every control destination, coefficient law or routing. Next implementation tasks: per-control disambiguation (multiple GAIN fields and gate ON), shared EQ/filter/timing/ratio handlers, keyed/detector input policy, per-slot identity, aggregate build target. Use existing common frontend; default dynamics host wet mix to 100% where appropriate and distinguish keyed inputs. Use bounded provisional conversions where justified. Omit destinations without evidence. Do not alter previously approved effects.

## Continuous delivery

Build Codex receives one pinned aggregate build handoff per completed batch. User reports listening results by ROM. Record actual builds and approval separately from source coverage. Prioritize concrete failures over numerical refinement of approved releases. No autonomous background progress implied; each active production session advances the published checkpoint.
