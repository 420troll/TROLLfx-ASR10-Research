# ARR50 V0.2 listening review — 2026-12-04
Installed source 8056acd3d0b8c06ccaf8c122143f4febd7eeb1b3; build report d22cb5c2718ee32739887d56bc9cb5040e588e06. User tested ROM01,07,08,14,16,17,37,39,40,41, collection mixer and state restoration. TESTED does not imply PASS.

- ROM01 missing usable dry blend; collection mixer issue. V0.3 adds independent latency-aligned output wet/dry, source commits 7c48355,55bb1db,0d1bcab. Verify native BUS3 dry where documented, avoid universal BUS3 dry assumption. ROM39 manual explicitly identifies BUS3 dry.
- ROM07 sounds comparatively good; user reports phaser edge dwell in review (exact affected slot not explicit). ROM37 negative-center ringing persists. Compare continuous modulation trajectories and original instruction sequences; no speculative shared core changes.
- ROM14/16/17 and six table-backed decay controls: confusing 10ms unit and nonlinear high-end steps. V0.3 native seconds formatting and discrete wheel stepping at 0d1bcab; compile/listen pending.
- ROM39 sounds good, user would like more pitch range. Manual original coarse ±12 semitones, fine ±99; preserve authentic mode. Extended ±24 mode is a future optional feature, not original; do not extrapolate signed DSP coefficients or expand UI without processing support.
- ROM41 user noted fine-only controls and rate/width. Manual confirms fine-only two voices, volume/pan, rate/width, one-semitone maximum detune and 10ms original transport delay. Eight main processing controls present; two external modulation assignments (source/destination/min/max) not exposed. No missing coarse semitone control.
- ROM40, state restoration tested; no explicit pass/fail notes. Do not mark approved solely from checklist.

Manual references (HTML page numbering): https://ensoniq.manymanuals.com/digital-pianos/asr-10/instruction-manual-11191/137 ; /138 ; /139 ; /140. Original Musician's Manual Section 6. Preserve original parameter ranges, separate extensions and external modulation roadmap.
