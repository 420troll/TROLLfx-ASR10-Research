# ROM07 and ROM37 continuous modulation comparison — 2026-12-04

Base research commit: `92087d660fecf8bdbbc995bd632c5c880d25cb37`.

## Comparison

The loaded ROM07 variation-1 package was replayed for 600,000 DSP frames at 29,761.895 Hz. Its continuously updated GPR 0x22 path (program arithmetic at PC 0x23 and 0x26) has a measured autocorrelation period of 178,710 frames, or 6.004658 seconds.

ROM37 was replayed at the same clock and frame count with Center −21 (`GPR 0x8C=0xE50000`), Width 99 (`GPR 0x8D=0x7F0000`), and Feedback 0 or 83 (`GPR 0x8A=0` or `0x6B0000`). The PC 0x0D MAC+ result, retired at PC 0x0E into GPR 0x92, reaches −10,092,544 in signed-24 output units. The existing emulator reports overflow during 126,174 of 600,000 frames. The end-of-frame modulation/audio envelope repeats at about 5.845 seconds. ROM07 and ROM37 use different code paths; this comparison does not assert a shared hardware law.

## Isolated repairs

Two temporary direct-core variants altered only the MAC writeback from instruction PC 0x0D to GPR 0x92. They did not change the accumulator, oscillator state, rate, controls, or other DSP instructions.

- **Boundary reflection:** reflect an out-of-range signed result at the nearest signed-24 boundary.
- **Smooth excursion compression:** preserve in-range values; for excess `e` beyond a boundary use `e*K/(e+K)`, where `K=0x180000`.

With Feedback 0, both reduce the near-negative-rail dwell from 126,185 frames (36,104-frame longest run) to 19 frames (3-frame longest run). Maximum 50-ms PCM16 RMS falls from 25,415.8 to 16,987.7 (reflection) or 16,987.5 (compression). With Feedback 83, dwell has the same reduction; maximum RMS falls from 24,374.7 to 23,065.8 or 22,368.2. The output envelope remains strongly periodic at approximately 5.845 seconds (autocorrelation 0.98952 for reflection and 0.99242 for compression at Feedback 83), so these tests reduce the pulse but do not remove its periodic signature.

The raw PC 0x0D trajectory is identical across the baseline and repaired runs. Example Feedback-83 vectors:

| DSP frame | Raw PC 0x0D result | Baseline | Reflection | Compression |
|---:|---:|---:|---:|---:|
| 377 | −8,828,402 | −8,388,608 | −7,948,814 | −8,044,916 |
| 1,001 | −10,033,752 | −8,388,608 | −6,743,464 | −7,584,512 |
| 2,001 | −10,074,690 | −8,388,608 | −6,702,526 | −7,574,855 |
| 156,109 | −8,388,360 | −8,388,360 | −8,388,360 | −8,388,360 |

The reflection map reverses excursion direction at the boundary. Compression preserves the incoming direction and reduces its slope toward an asymptote. Both are compatibility experiments only. Neither is verified original ASR-10 hardware behavior or ready for production integration. Physical hardware behavior remains unknown.

## Reproduction pins and data limits

The direct-core baseline is `src/es5510.cpp`, SHA-256 `5b2cb8ed54bfd885135ecd48456984097d9cf018ecb9bae762d0c1ff42ad7113`. The temporary modified source, runner and binary hashes, checkpoint hashes, complete per-condition metrics and formulas are in [`rom07-rom37-continuous-modulation-compatibility-2026-12-04.json`](../research/evidence/rom37/rom07-rom37-continuous-modulation-compatibility-2026-12-04.json). All modified sources, builds, full per-frame CSVs and audio CSVs are under `/tmp/rom37-targeted-differential`; none changed the repository's core or production code. Private package/capture payloads remain local.
