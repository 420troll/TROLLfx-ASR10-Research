# ROM13 Wah Range V0.2 experimental handoff

Baseline AR12 production 206d8df6db4f019bfbca335d62451dd8ddb8e2d7. User listening: ROM11,14,15,16,17,18,19,25,42 PASS; ROM13 repair. Preserve all ten installed V0.1 bundles.

Reproduction Jerry's Patch, Wah Center 56, Wah Range below approximately -55, Feedback 0, Compressor 0, Distortion Input 39, Output 99, three bus levels 100%. User reports self-resonance. Original Jerry factory center 0 range +99; center 56 is edited.

Evidence 9255d093ae37466f7e5de3f5aa6b961a4cc30e53, research/evidence/cpu-continuous-processing-rom11-13.json: ROM13 callback target=max(clamp_s8(floor(K*M/32768)+B),-F), F=u8[A5+6], B=s8[A5+7], source signed word, 357-frame median cadence, GPR91 signed byte shifted 16. Original Down Time center84 range-99 first write 940000 (-108), legacy nominal direct encoder 810000 (-127). The edited descriptor and GPR capture below confirm F is the raw Wah Center floor. OpenASR audio at the five requested Jerry's Patch settings decayed to the silence floor within four seconds; it did not self-resonate. The V0.2 source-level comparison reveals that the coupled encoder currently receives display integers without converting them to the original signed raw parameter domain. No production plug-in was built or rendered for this comparison.

Candidate commit 57de715755e1dc6b8bad1d07560e997242dbe5d5. Identity/build pin 857fa8946bfaaa5730499b4d2af4860bd74db656. Build ASR10_PC_ROM13WAH02=ON; ROM13WAH02_FACTORY_ASSET_ROOT and ROM13WAH02_RUNTIME_ASSET_ROOT; target TrollfxASR10PCROM13WAH02 or TrollfxASR10ROM13WAH02Rom13V02. New class ID/state magic. No compilation performed by ChatGPT.

Research Codex: completed the requested center 56 / range -54, -55, -56, -60 and -99 reproduction. See [ROM13 Wah Range V0.2 evidence](../research/evidence/rom13/wah-range-v02.json) for raw operands, callback writes, audio measurements, capture hashes and V0.2 comparison. The trace confirms GPR91 is bounded at -raw Center. No raw capture, ROM or OS image was published.

Build Codex: verify coupled encoders for all 128*255 raw pairs, four factory first-write vectors, raw alias retention, center/range independent edits in either order, portable regressions and bounded VST3 validation. Compile/install V0.2 side by side; publish report. If original OS contradicts floor hypothesis, do not promote candidate. No shared DSP changes or alterations to nine passes. Keep output level low for initial listening because resonance is reported.

## Focused ROM13 results — 2026-12-03

Variation 2 displayed `JERRYS PATCH`. The original callback entry was `0x02B870`, with `A1=0x002B600`, variation selector 1 and descriptor `A5=0x002B90E`. At Center display 56, `A5+6=0x48` (raw +72), and the original center edit wrote GPR `0x90=0x480000`.

| Wah Range display | `A5+7` signed raw | Settled callback GPR `0x91` | Interpretation |
|---:|---:|---:|---|
| -54 | -69 | `0xBB0000` (-69) | above floor |
| -55 | -71 | `0xB90000` (-71) | above floor |
| -56 | -72 | `0xB80000` (-72) | at floor |
| -60 | -77 | `0xB80000` (-72) | bounded at floor |
| -99 | -127 | `0xB80000` (-72) | bounded at floor |

At these negative-range settings the settled output is `shifted_byte(max(signed8(A5+7), -unsigned8(A5+6)))`; the previously recovered callback equation retains its modulated pre-floor term. The panel handler first writes the selected raw Range directly to GPR 0x91. At -60 it briefly wrote `0xB30000` (-77), then the callback restored the -72 floor 144 DSP frames later. At -99 it briefly wrote `0x810000` (-127), then the callback restored `0xB80000` (-72) 228 frames later. Callback cadence remained 357 DSP frames. At the tested settings, each isolated 440 Hz burst was followed by a decaying tail that returned to the output silence floor by four seconds. No sustained self-resonance appeared in this OpenASR capture.

The current V0.2 paired encoder is passed host display values directly by `FactoryProgramController`. For Center 56 / Range -54 it therefore predicts GPR `0x90=0x380000`, GPR `0x91=0xCA0000`; the original capture is `0x480000`, `0xBB0000`. Convert the display controls to retained original raw values first, then apply the callback floor. Preserve direction-dependent raw aliases and full UI ranges. This is a numerical source comparison, not a production audio comparison. The first DSP instruction consuming GPR `0x90/0x91` and physical hardware behavior remain unverified.
