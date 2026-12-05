# ROM04/ROM05 numerical completion — 2026-12-05

Original OS 3.53/OpenASR captures complete the secondary delay bounds, selector-0E mix lookup, directional feedback aliases, and all four variation initialization write sets. The machine-readable vectors and local-artifact hashes are in [the completion evidence JSON](../research/evidence/shared-calculations/rom04-05-delay-completion-2026-12-05.json).

Research baseline: `5ed65b208e60fa594c3c50219e688fe0c002234d`. Production candidate reviewed: `06e3946341587de1f05cd00aacbb43e76ef7db4f`. No production files were changed.

## Secondary delay bounds

Both secondary time controls independently cover **0–150 ms** in ROM04 and ROM05. This is directly observed on GPR `0x0F` (left) and `0x10` (right), including both endpoints.

| ROM | Display | GPR | Minimum 0 ms | Maximum 150 ms |
|---|---|---:|---:|---:|
| ROM04 | BS2 TIME L | `0x0F` | `0xEA6200` | `0xFBF600` |
| ROM04 | BS2 TIME R | `0x10` | `0xEA6200` | `0xFBF600` |
| ROM05 | BS2 TIME L | `0x0F` | `0xDF7200` | `0xF93A00` |
| ROM05 | BS2 TIME R | `0x10` | `0xDF7200` | `0xF93A00` |

The exact arithmetic is `((display × multiplier + offset + 1) & 0xFFFF) << 8`:

- ROM04: multiplier `30`, offset `0xEA61`.
- ROM05: multiplier `44`, offset `0xDF71`.

All captured anchor values, including 0, 1, 50, 60, 149, and 150 where applicable, match the production candidate. The earlier 0–2000 listing describes the primary delay controls; it does not describe BS2 TIME L/R.

## Selector 0E mix table

ROM04 selector `0x0E` enters `FFF978C6`; its handler reads table base **`FFFBAB02`**. For the captured default display 23, `(A6)` supplies raw index `0x1E` (30), `ADD.W D2,D2` forms byte offset `0x003C`, and the lookup address is `FFFBAB3E`. The loaded word is `0x3200`; after the handler shifts it left eight bits, the ordered mix writes begin with GPR `0x7A = 0x320000`, then GPR `0x7B` receives the complementary table coefficient.

Both ROM04 and ROM05 complete selector-0E sweeps reproduce all captured GPR pairs against table B in `rom10_mix_coefficients.hpp`: **0 mismatches**. The descending trace covers displays 0–99; ascending data begins at the factory value 23. The captured up/down paths differ at 21 of 77 shared display points because the original raw index preserves direction history. Production’s alias-preserving encoder matches the captured path exactly.

## Feedback aliases and initialization

Ascending and descending raw aliases were checked for both feedback controls in both ROMs. Production encoder comparisons have **0 mismatches** across the captured paths:

| Control | Factory display | Up transitions | Down transitions | Direction-dependent shared points |
|---|---:|---:|---:|---:|
| ROM04 BUS1 FEEDBACK | 19 | 80 | 99 | 23 / 81 |
| ROM05 BUS1 FEEDBACK | 19 | 80 | 99 | 23 / 81 |
| ROM04 BUS2 FEEDBACK | 25 | 74 | 99 | 21 / 75 |
| ROM05 BUS2 FEEDBACK | 25 | 74 | 99 | 21 / 75 |

All four original variation selections now have ordered startup GPR writes captured. The exact raw values are in each `initialization-summary.json` and the complete evidence JSON. The secondary delay defaults remain the same across variations except that V2 uses right display 150 ms; its original right GPR is `0xFBF600` for ROM04 and `0xF93A00` for ROM05.

### Production variation alias gap

The production candidate has exact raw variation lookups for the V1 seeds, but V2–V4 BUS1 feedback aliases are not in `factory_raw_variations.hpp`. When recall uses `assign_display` from the previously selected raw value, the resulting alias depends on selection history. For either ROM, the original default is raw feedback index 24 (`0xE7E7E8`) at display 19 and index 70 (`0xB9B9BA`) at display 54. The candidate may instead select raw 25 (`0xE6E6E7`) or 69 (`0xBABABB`) for those same displays. This is a one-count raw-alias discrepancy, not a coefficient formula discrepancy. Six of the 16 source-variation to target-variation transitions mismatch in each ROM. For example, recalling display 19 from raw 127 produces candidate raw 25 / `0xE6E6E7`, while original variation initialization uses raw 24 / `0xE7E7E8`; recalling display 54 from raw 24 produces candidate raw 69 / `0xBABABB`, while original uses raw 70 / `0xB9B9BA`. The evidence JSON contains the full transition matrix and recommended per-variation raw lookup rows. Add those captured aliases if production variation recall must reproduce original initialization independently of selection order.

No production change was made as requested.

## Stereo impulse comparison

V1 original and production renders used the same package program, register schedule, 0.25 impulse, rate, and stereo output. Separate impulses exercised BUS1/SER0 primary delays and BUS2/SER2 secondary delays. Each capture contains 32,768 frames per stereo channel.

Production output is **two DSP frames later** than original. After shifting production earlier by two frames, all samples match exactly for ROM04 and ROM05 on both input paths: aligned RMS and peak difference are zero. The unaligned peak difference is 0.24993896 because of that fixed latency.

First delayed echoes are observed at:

| ROM / input | Left echo after impulse | Right echo after impulse |
|---|---:|---:|
| ROM04 BUS1 | 10,501 frames (352.90 ms) | 21,001 frames (705.63 ms) |
| ROM05 BUS1 | 15,401 frames (349.34 ms) | 30,801 frames (698.66 ms) |
| ROM04 BUS2 | 1,501 frames (50.43 ms) | 1,801 frames (60.51 ms) |
| ROM05 BUS2 | 2,201 frames (49.91 ms) | 2,641 frames (59.89 ms) |

The observed feedback echoes and mixing output also match sample-for-sample after latency alignment. Variation-specific audio comparisons were not rendered for V2–V4; their initialization writes were captured numerically.

## Provenance and limits

The original runner was based on OpenASR commit `6779dc8a93dbecb30c3ad445ea24aeeb4ec9a03b`; its local serial-capture instrumentation and private artifacts are identified by SHA-256 in the evidence JSON. Production source paths are pinned to `06e3946341587de1f05cd00aacbb43e76ef7db4f`.

Original firmware, raw logs, validated packages, and audio captures remain local. This establishes emulator agreement; it does not claim physical-silicon verification.
