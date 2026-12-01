# PC Batch 03 — V0.1 Windows listening candidates

Production branch: chatgpt/pc-batch-03. Source pin: 8b9361845fb561ac1d0c82e92d43dae3152e72b8. Parent Batch 02 handoff: 7b7e384. Existing approved binaries and Batch 02 installation must remain untouched.

| ROM | Effect | Native mapped controls |
|---|---|---:|
| 20 | REVRSE REVB2 | 11 |
| 21 | GATED REVERB | 18 |
| 22 | NLIN REVRB 1 | 23 |
| 23 | NLIN REVRB 2 | 22 |
| 24 | NLIN REVRB 3 | 23 |

Build only when the current Batch 02 build/install is complete. Use separate Batch 03 build directory and existing Windows VST3 SDK/toolchain. Configure ASR10_PC_BATCH03=ON; BATCH03_FACTORY_ASSET_ROOT=<existing local validated assets with provider-index.tsv>; BATCH03_RUNTIME_ASSET_ROOT=<path visible to Windows host>. Disable other opt-in ROM and batch targets. Build Release aggregate TrollfxASR10PCBatch03, individual targets TrollfxASR10Rom20V01 through TrollfxASR10Rom24V01. Install only five new bundles in the established Ableton VST3 folder. Use existing private assets; do not publish firmware. Report source SHA, five results and exact compiler/asset errors, installation paths, and basic load if readily available. Do not modify production mappings or undertake research.

Research base 0f0953e, audit bbb0251, shared handlers fc7e393, native mappings 91b50aa, identities de84c84. Original ES5510 engine and common frontend reused, split stereo input selection inherited from Batch 02. Static checks passed 97 distinct native control definitions, all 20 variation default arrays, seven 24-bit timing address bounds. 189 distinct observed register-write records used as anchor corrections within full-range provisional encoders. 63 direct envelope coefficients with candidate nearest timing selection (12 Batch 03 observations matched); 48 threshold words for -48..-1 candidate indices (four observations matched), lower threshold region estimated. Nonlinear envelope level interpolation, gate decay, shared raw conversion, and actual serial input semantics remain provisional. ROM21 retrigger threshold and ROM23 reflection-2 time omitted because isolated destinations not established; original initialized values retained. Factory variation display defaults are not proof of raw-state equivalence. Physical delay RAM bounds, routing, compilation and actual sound remain unverified. No desktop validation gate; user listening is decisive.

User listening: stereo wet playback, bypass and mix; hold/attack/release, trigger response, reverse/gate behavior, all nine nonlinear envelope controls, damping, diffusion, density, reflection times/sends, balance, four variations. Note missing or nonfunctional controls, distortion, silence, or unstable behavior. Report by ROM; do not reopen approved effects without a specific reason.
