# ROM12 callback correction V0.1 — integration handoff (2026-12-05)

Production baseline: 1a4d8bf9b382278f29e8a8177c5fa0b93318e53f (chatgpt/arr50-v05-delay-completion).
Original evidence pin: 5ed65b208e60fa594c3c50219e688fe0c002234d (research/all-rom-firmware-evidence).
Sources at that pin: research/evidence/callback-operands-2026-12-03/ROM-12-V1.json through V4.json; research/evidence/rom12/variation-3-callback-full-trace-2026-12-05.json; variations.json and control-transactions.json in the same directory.

## Reconciled arithmetic
Use existing rom12_target (signed MULS.W source and signed scale, unsigned base, clamp 0..0x7fffff) and Rom12Smoothing. Older manifest unsigned-source wording is not authoritative; VAR3 instruction C1C1 confirms signed multiplication. Nonzero negative source for relocated VAR3 and signedness for other variants still need live confirmation. Captured factory vectors (selector, scale, base, source, target):
- V1 00 00 17 0000 170000 (first write 05C000 observed).
- V2 00 00 12 0000 120000 (first write 048000 observed).
- V3 05 20 03 0000 030000 (state 11FFFD -> 0E3FFD; state 030111 -> 0300CC observed). Zero-state first write 00C000 is derived, not captured.
- V4 03 40 06 1200 0F0000 (first write 03C000 observed); neutral source target 060000, derived, not observed.
Hex throughout. V1/V2 source value is immaterial with zero scale. V3 older D7FF word attribution rejected by live read at A4+1A. 38FFF7 is weighted sum, not target. State at FF8000; nominal median 357 DSP frames at 29761.895 Hz. Do not equate DSP GPR with CPU state immediately after an editor write.

## Parameter binding / production change
LCD FC defaults 18,14,2,4; Q 4,8,12,8; modulation Wheel+0, Wheel+0, KBD+25, Pedal+50. Source offsets for V3/V4 1A/10. Original V3 descriptor A5+12 selector, +13 scale, +5 base. V1 FC handler FFF9787C selector 01, edit 18->19 writes GPR85=180000 directly, then 173FFD,176FFD,1793FD,17AEFD,17C33D,17D26D; reverse direct 170000 then 17BFBC,178FCD,176BD9,1750E2,173CA9,172D7E. DSP PC 0F MAC-right consumes each. Current candidate restores immediate write after runtime state adoption, preserving independent smoothing state; pre-adoption path unchanged. Same-frame callback ordering and startup handover remain provisional. Existing runtime supports V1 only; do not enable V2–4 until correct target/retained state and startup ownership are established. Existing display encoder provisional outside two direct anchors. Do not substitute captured modulated V4 target for base FC. Host performance modulation remains outside existing production policy; neutral host automation is not keyboard/pedal reproduction.

## Validation actually performed
Independent integer replay (JavaScript): 4/4 factory target calculations, 2/2 VAR3 state vectors, 12/12 V1 callback writes across up/down edits matched. Added C++ regression checks in existing tests/test_original_cpu_background.cpp, including bounds, convergence and nominal clock. C++ suite and plugin build not executed in this session. No binary installed; no listening approval. Exact original scheduler phase and variation-specific reset/recall not verified.
Source commits 2cc9d1de3bd41a379f6f135f17cd72ecc27754cb (anchors), a2752ec05013ca978deb4468cf225bea3106123c (runtime), 7f5a6b703d51ee55084f788aa39b31f08737509b (tests).

## Integration gate
Build Codex: compile existing test_original_cpu_background target in Release and run it; run runtime and ARR50 tests; replay V1 direct edit followed by callbacks with retained-state adoption, including same-frame and pre-adoption edits. No installation until tests and candidate identity confirmed. Research Codex: reuse existing original OS traces; capture only missing V2–4 FC min/default/max and reversals, V3/V4 signed source extremes and modulation source/amount edits, startup/reset/variation switching (CPU state, GPR85, descriptor and first callback phase), exact cadence distribution and PC0F consumption. Capture direct editor writes versus callback state separately. Export derived vectors only, no proprietary data. After evidence, generalize runtime ownership across variations with per-instance state and known host source policy; verify complete encoder range. Preserve existing approved ARR50 binaries and all other ROM paths.
