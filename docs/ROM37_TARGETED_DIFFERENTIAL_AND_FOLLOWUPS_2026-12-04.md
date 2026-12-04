# Targeted ROM37 differential validation and remaining production-support evidence — 2026-12-04

Base: `b31a2c20dab59bfc652a7800d697d15040f1549f` on `research/all-rom-firmware-evidence`.

## ROM37 matched replay

Thirty settings rendered for 600,000 DSP frames each (20.160007 s at 29761.895 Hz), with identical validated initialization writes, 125-event factory schedule plus three static edits (128 ordered writes total), route and input. The private source package, schedule and PCM CSVs remain local. The test uses the existing AR DSP Lab matched renderer from its research worktree; no active production branch or release plugin was touched.

### Results

| Center | Width | Feedback | GPR92 negative-rail entries (frame) | 50 ms output RMS min–max, PCM16 | Direct/OpenASR vs corrected MAME |
|---:|---:|---:|---|---:|---|
| -75 | 50 | 0 | 376, 145138, 319099, 493059 | 4086.6–25416.2 | exact (0 differing register frames, 0 differing audio samples) |
| -75 | 50 | 83 | 376, 145138, 319099, 493059 | 4073.8–24371.9 | exact (0 differing register frames, 0 differing audio samples) |
| -75 | 79 | 0 | 376, 139562, 313522, 487483 | 2950.5–25416.2 | exact (0 differing register frames, 0 differing audio samples) |
| -75 | 79 | 83 | 376, 139562, 313522, 487483 | 3868.3–24379.6 | exact (0 differing register frames, 0 differing audio samples) |
| -75 | 99 | 0 | 376, 137686, 311647, 485607 | 2499.8–25416.3 | exact (0 differing register frames, 0 differing audio samples) |
| -75 | 99 | 83 | 376, 137686, 311647, 485607 | 3419.7–24371.9 | exact (0 differing register frames, 0 differing audio samples) |
| -50 | 50 | 0 | 173769, 347732, 521693 | 3113.9–20832.0 | exact (0 differing register frames, 0 differing audio samples) |
| -50 | 50 | 83 | 173769, 347732, 521693 | 3747.5–22825.6 | exact (0 differing register frames, 0 differing audio samples) |
| -50 | 79 | 0 | 376, 149647, 323608, 497568 | 2537.1–25416.0 | exact (0 differing register frames, 0 differing audio samples) |
| -50 | 79 | 83 | 376, 149647, 323608, 497568 | 4021.5–24371.9 | exact (0 differing register frames, 0 differing audio samples) |
| -50 | 99 | 0 | 376, 145265, 319226, 493186 | 2549.8–25416.2 | exact (0 differing register frames, 0 differing audio samples) |
| -50 | 99 | 83 | 376, 145265, 319226, 493186 | 2730.3–24377.7 | exact (0 differing register frames, 0 differing audio samples) |
| -21 | 50 | 0 | none | 2617.7–5293.3 | exact (0 differing register frames, 0 differing audio samples) |
| -21 | 50 | 83 | none | 4038.3–11907.7 | exact (0 differing register frames, 0 differing audio samples) |
| -21 | 79 | 0 | 173823, 347785, 521746 | 1845.0–20818.3 | exact (0 differing register frames, 0 differing audio samples) |
| -21 | 79 | 83 | 173823, 347785, 521746 | 1950.2–22821.0 | exact (0 differing register frames, 0 differing audio samples) |
| -21 | 99 | 0 | 376, 156108, 330069, 504030 | 1784.3–25415.8 | exact (0 differing register frames, 0 differing audio samples) |
| -21 | 99 | 83 | 376, 156108, 330069, 504030 | 2277.4–24374.7 | exact (0 differing register frames, 0 differing audio samples) |
| 0 | 50 | 0 | none | 2612.7–5089.4 | exact (0 differing register frames, 0 differing audio samples) |
| 0 | 50 | 83 | none | 3074.7–12769.2 | exact (0 differing register frames, 0 differing audio samples) |
| 0 | 79 | 0 | none | 1779.4–5331.9 | exact (0 differing register frames, 0 differing audio samples) |
| 0 | 79 | 83 | none | 2258.1–13099.9 | exact (0 differing register frames, 0 differing audio samples) |
| 0 | 99 | 0 | none | 1853.8–5883.9 | exact (0 differing register frames, 0 differing audio samples) |
| 0 | 99 | 83 | none | 1634.6–13761.1 | exact (0 differing register frames, 0 differing audio samples) |
| 21 | 50 | 0 | none | 1813.7–5895.8 | exact (0 differing register frames, 0 differing audio samples) |
| 21 | 50 | 83 | none | 1510.5–12981.2 | exact (0 differing register frames, 0 differing audio samples) |
| 21 | 79 | 0 | none | 1824.6–5901.0 | exact (0 differing register frames, 0 differing audio samples) |
| 21 | 79 | 83 | none | 2491.7–11299.9 | exact (0 differing register frames, 0 differing audio samples) |
| 21 | 99 | 0 | none | 1860.1–5922.6 | exact (0 differing register frames, 0 differing audio samples) |
| 21 | 99 | 83 | none | 1854.1–11553.9 | exact (0 differing register frames, 0 differing audio samples) |

All 30 direct-core versus corrected-MAME runs are bit-exact for register writes and serial output. FactoryRuntime also matches direct-core audio after its 2-frame alignment. The equal outputs are cross-emulator agreement, not proof of ES5510 silicon fidelity. GPR92 rail entries occur in 16/30 trials; no entries occur for Center 0 or +21, and Width 50/Center −21. Feedback 0 still produces rail entries in negative-center cases, so feedback is not required for the rail event.

### Address and pipeline isolation

At frame 1, PC `0x00`, the first RAM request differs: direct word-domain wrapping requests word `0x6478`; the pre-correction MAME byte-domain wrap requests `0x6477`. The proposed word-domain correction aligns that request. However, in the address-only baseline, later state/audio still diverged. The first model-state divergence was the MAME conditional skip at PC `0x0B`: it checks stale CCR before retiring the prior ALU result, skips the `MOV GPR[0] → GPR[0x27]`, and leaves GPR `0x27=0x7FFFFE` instead of OpenASR’s `0x7FFFFD`. The first audio difference was frame 337, SER1 right: 3401 (OpenASR) versus 3402 (old MAME).

Moving the MAME skip evaluation after prior ALU writeback/CCR update fixes the first divergence. With that isolated timing fix, byte-domain and word-domain address variants both match OpenASR across the tested 20.16-second replay. The request-address discrepancy did not contribute to audio/register differences under this tested initialization, DRAM and input. Other delay contents and silicon behavior were not tested.

The uninterrupted trace captured PCs `0x0B–0x20` at frame 156108 without resetting accumulator or pipeline state. At PC `0x0C`, the delayed ALU move sets MACH from Center `0xE50000`; PC `0x0D` schedules `MAC+ GPR[0x92] × GPR[0x8D]`; its writeback at PC `0x0E` is GPR `0x92=0x8000F8`, with parallel ALU subtraction producing GPR `0x93=0x7FFF08`. This confirms the emulated pipeline sequence only. ESP Specification Rev. 2.4 calls ALU writes to MACH undefined, so the first silicon state that could distinguish hardware remains that PC `0x0C` operation and the subsequent PC `0x0D/0x0E` result.

No defensible silicon arithmetic correction is established. Do not change the shared core, disable saturation, or infer a hardware limiter from this software comparison. Physical ES5510 instrumentation remains required to establish the result of ALU-to-MACH at PC `0x0C`.

Machine-readable per-condition results and hashes: [`research/evidence/rom37/targeted-differential-validation-2026-12-04.json`](../research/evidence/rom37/targeted-differential-validation-2026-12-04.json). Earlier isolated arithmetic and specification evidence: [`es5510-address-and-pulse-arithmetic.json`](../research/evidence/rom37/es5510-address-and-pulse-arithmetic.json), [`es5510-mac-diagnostic-variants.json`](../research/evidence/rom37/es5510-mac-diagnostic-variants.json).

## Remaining production-support targets

These are evidence-led status updates from already collected sources. No broad capture campaign was run.

### ROM04/05 factory values and routing

Existing verified variation-1 editor points remain discrete knots: ROM04 BS1 TIME L `350→GPR 0x0B=0x290500`, `351→0x292300`; BS1 TIME R `700→0x0C=0x520900`, `701→0x522700`; BS2 TIME L `50→0x0F=0xF03E00`, `51→0xF05C00`. ROM05 BS1 TIME L `350/351` writes GPR `0x0B=0x3C2900/0x3C5500`. The isolated impulse screen confirms ROM04 SER0/BUS1 and SER2/BUS2 have delayed/tail energy; ROM05 likewise, with smaller measured tail response on SER2. SER3 was impulse-suppressed for these variation-1 package runs. These are routing classifications, not gain/mix-law recovery. Existing route captures and curated files: `research/evidence/rom04/routing.json`, `research/evidence/rom05/routing.json`, `research/evidence/serial-routing-impulse-classification.json`.

Factory variation LCD defaults do not reveal the internal raw startup aliases. The package checkpoints published to Git contain hashes only; proprietary checkpoints and full GPR values remain private. The remaining variation raw aliases therefore remain unresolved and need a selected-variation original callback/initialization trace before numerical values can be published.

### ROM17 decay pointer

Existing reversible editor capture confirms display `DECAY TIME=0.71 ↔ 0.73 ↔ 0.71` writes only GPR `0x6E: 0x1B0000 ↔ 0x1C0000 ↔ 0x1B0000` on two trials. It does not identify the callback table pointer or DSP consumer. The inventory status remains unresolved; no pointer is inferred from the two display points. Sources: `research/evidence/rom17/coefficient-calculations.json`, `research/evidence/rom17/source-index.json`, and the private log SHA listed there.

### ROM12 variation-3 target mismatch — corrected by existing callback trace

Directly reading the already-collected callback id 1698 corrects the earlier inference. At frame 1570494, entry `0x02A76A`, the relocated variation-3 callback records D2=`0x0038FFF7` at PC `0x02A7BA`, then `0x000E3FFD` at PC `0x02A7BC`; it writes GPR `0x85=0x0E3FFD` at frame 1570496. The CPU target intermediate is therefore `0x38FFF7`. The previously reported `0x38FFF4` was inferred, not directly captured. The candidate unsigned equation `2×0xD7FF×0x20 + (0x03<<16)` yields `0x38FFC0`, short by `0x37`.

The same trace contradicts assigning `0xD7FF` to the live A4-indexed source read: at PC `0x02A77C`, A4=`0x1488`, D0=`0x1A`, and the trace's read at A4+D0 is `0x0000`; D0 is zero at the next PC. The descriptor selector/scale/base bytes remain captured, but the active relocated routine's source provenance and full arithmetic are not yet recovered. A separate disassembly of the ROM-resident variation-1 callback at `0xFFF9FC8E` shows a signed `MULS.W` path; that code must not be applied automatically to the relocated variation-3 callback at `0x02A76A`.

Action: keep the current equation out of production. Recover the relocated callback instruction words and missing CPU registers from a targeted trace before proposing a numerical correction. Evidence: `research/evidence/rom12/variation-3-target-discrepancy-2026-12-04.json`; raw callback log hash `82246a4ac51225dbe21d201d5f2a1d269cf2155e0196e59eaf9ebda9bd19c02c` (private path in JSON). No new callback sweep was performed.

## Reproduction pins and limits

Base research source commit: `b31a2c20dab59bfc652a7800d697d15040f1549f`. Direct core source: `src/es5510.cpp` SHA-256 `5b2cb8ed54bfd885135ecd48456984097d9cf018ecb9bae762d0c1ff42ad7113`. MAME-derived core: `third_party/trollfx_mame_es5510/mame_es5510_standalone.cpp` SHA-256 `f8dd896cab990be05f1dd723e021d94f9b8e3c50aa861a5ccb86b6bdfd347cd8`. The two isolated test binaries and patched source hashes are listed in the JSON; they remain in `/tmp/rom37-targeted-differential` and are not repository modifications. Raw package, captures, WAV/CSV audio and firmware remain local. No production source was modified.
