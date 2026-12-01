# Post-final-batch research intake — 2026-12-01

Research branch research/chatgpt-numerical-families advanced exactly four commits from 4b3955a to bc9114e6036ad96f2d36dffd6e593fed17cadc24 (GitHub compare verified). Local firmware evidence remains 496c0dc. Final production release source pin 7058aaf, build handoff edb0518, session checkpoint bb49078 remain intact; do not change V0.1 installation source during the build/listening cycle.

## Intake results

- CHATGPT_FINAL_BATCH_DELAY_RATE_IDENTITY.json: independently recomputed 32/32 captured address words across 12 bindings, and 8/8 feedback words from inferred raw values. Existing ROM04/05 (30/44 words per ms plus one) and predelay slopes supported by observations. Physical rate, END and DRAM boundaries still need validated private asset inspection. ROM02 initialization manifest supports 60 active instructions, contradicting stale catalog 89. ROM03's catalog linkage to ROM02 replay is not proof of its physical rate. Do not infer 44.1 kHz from address slope alone. ROM05 1300 ms captured catalog maximum conflicts with earlier user manual 2000 ms; retain bounded candidate until resolved.
- CHATGPT_FINAL_BATCH_DISTORTION_VCF_SPEAKER.json: research reports 20/20 nonlinear gain, 18/18 scalar, 4/4 envelope timing, 12/12 signed dB gain, 6/6 mid EQ, 6/6 EQ Q. VCF resonance low/upper regime candidates each match two points only. DO NOT extrapolate either across Q1..25. In particular review the existing ROM12 V0.1 dist_q reciprocal preview when preparing the revision; it is not original full-domain evidence. ROM31 cabinet state, ROM27 bypass, ROM32 trim, ROM50 LP remain unresolved. No independent full-family validation performed in this intake.
- CHATGPT_ROM12_CUTOFF_SMOOTHING.json: independently reproduced 12/12 updates as previous state + floor((target-previous state)/4). This is a signed arithmetic shift, not truncating division toward zero. Separate retained smoothing state from static target write. Cadence, actual CPU instructions, modulation signal, initialization and serialization are not proven; do not run once per host block or sample arbitrarily. ROM11 feedback target first/last matches, intermediate writes remain unexplained.
- CHATGPT_REVERB_MISSING_CONTROL_FOLLOWUP.json: independently reproduced ROM23 REFL2 TIME=85 initialization writes to 07/1A, offsets 58440/61966, slope30. Factory display defaults 85,11,58,45 ms. Candidate binding, not isolated edit. 85 ms address endpoints fit 16-bit range (60990 and 64516). Confirm reversible edit/legal domain before production revision. ROM21 retrigger selector00 no GPR writes; investigate firmware-side state. ROM19 BUS1/diffusion destinations remain unknown.

## Next local extraction priorities

1. Inspect private manifests and actual execution cadence/END/DRAM, especially ROM02/03/05; obtain ROM02 real variation defaults. Coordinate with Build Codex so this does not delay independent installs.
2. ROM12 cutoff update caller/cadence and Q table; ROM11 feedback transient, ROM13 wah range caller; ROM27 Q and bypass. ROM31 variation state and routing; ROM32 trim; ROM50 LP. No broad repeat sweeps.
3. Complete pending Batch04 filters and Batch05 pitch/rotor/chorus. ROM23 reflection2 isolated edit; ROM21 retrigger and ROM19 missing edits.

After actual build/listening reports, use separate versioned fixes; no approved binary replacement. Research advances in parallel, not a new release gate. Original ES5510 programs remain the production foundation.
