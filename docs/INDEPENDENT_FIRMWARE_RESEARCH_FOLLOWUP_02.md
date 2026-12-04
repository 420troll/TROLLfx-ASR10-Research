# Independent fidelity follow-up

Production inspected: 9dc8f0981ce3fbab69258290f0889e260d86060f (ARR01 branch tip; release pin remains protected). Original evidence 9255d093ae37466f7e5de3f5aa6b961a4cc30e53; earlier numerical evidence 4e091916fc4a3a0de963129bfa1180faf5a01547. No production modifications or new local OS execution.

## Delay presets
8 V1 control seeds, 18 unique conditional V2–4 raw candidates, 6 ambiguous V2–4 fields. Unique candidates are not observed factory state. Proposed ROM05 reuse ROM04 raw encoders and V1 seeds; extend raw recall table only with confirmed or explicitly conditional values. Maintain one-bus insert policy. Research Codex: inspect existing recall logs first; if absent capture V2–4 four raw bytes and ordered mix/feedback writes for ROM04/05. No sweep.

## Reverb
Existing selector09 audit already verified diffusion 32, definition 10, envelope 18, density 12. New regression vectors include original raw operand and paired writes, plus detune depth half-shift 6/6. Production batch02 diffusion/density direct display pair is consistent with observed raw identity where indicated; definition uses legacy ceil_raw; depth uses ceil_raw/2. Do not globally swap display conversion: rate/depth domains differ. Decay_index remains logarithmic interpolation; request actual time table lookup only. ROM23 REFL2 candidate already implemented, isolated validation pending. ROM19 unobserved BUS1/diffusion destinations not promoted.

## Filter/amplifier
Existing nonlinear gain, signed EQ gain, EQ Q and frequency family evidence should be reused. ARR01 ROM28–30 uses shared EQ and guitar lowpass helpers, but highpass pole fallback remains approximate; ROM27 post-Q table and pre-EQ HP unresolved; ROM31 only output gain, missing bus mixes/cabinet initialization; ROM32 shares EQ primitives, trim unresolved. No invented register bindings. Target existing trace or focused lookup/cabinet recall only.

## Pitch/modulation
Original table interpolation rechecked 26/26; ARR01 pitch_candidate still pow-based. Replace with shared signed-24 table interpolation using integer truncation toward zero and raw fine, retaining two separate table families (39/41 vs 40). Do not clamp/extrapolate ±12 outward fine as original without evidence; use explicit provisional endpoint behavior pending original trace. Raw display equivalence 26/26 under generic display table; inversion is derived, not direct operand trace. Preserve exact existing anchors and verify both edit orders. ROM40 direct signed REGEN already implemented; no change. Existing modulation audit rate/delay primitives are reusable, but width and feedback domains are effect-specific. No shared core change.

Compact vectors and narrowly scoped requests: research/evidence/independent-fidelity-regression-v2.json. No build or install requested. Production integration remains with primary GPT.
