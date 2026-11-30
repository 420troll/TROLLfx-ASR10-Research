# SMALL PLATE L/R Balance Mapping — V0.3

## Finding

ROM-17 variation 1 on OS 3.53 writes a two-register pair for each balance edit, in this order: GPR `0xA5`, then GPR `0xA4`. The side held at full coefficient is refreshed as well as the attenuated side. Negative balance attenuates `0xA5` and keeps `0xA4` at `0x7FFF00`; positive balance keeps `0xA5` at `0x7FFF00` and attenuates `0xA4`. The earlier provisional implementation incorrectly changed only `0xA5`, kept `0xA4` fixed, and allowed the provisional positive extrapolation to cross the coefficient range. That made the right channel fail to recover after moving back from hard-left.

## Original OS evidence

- Factory effect: ROM-17 SMALL PLATE, variation 1.
- Instrument: OS 3.53 under OpenASR; the display-driven sweep made no machine reset between edits.
- Coverage: all displayed values `-99..+99`, increasing and decreasing transitions; 396 captured transitions include the trip to each endpoint and exact return to the starting display (`-5`).
- The original host-write order is retained. Each step records both GPRs; no write is dropped merely because one coefficient repeats.
- Some display values resolve to different raw coefficient states depending on edit direction. V0.3 therefore carries separate fixed increasing/decreasing coefficient tables instead of guessing one algebraic curve.
- Private source log: `/home/gamer/research/private-results/small-plate-balance-followup-20261130-v2/slot-17-l-r-balance.log`, SHA-256 `9677d4c6e10967f7c239243047530b1c570708c82c7dfb0e96a987850008387c`. The complete parsed ordered transactions remain private at `balance-transition-map.json`; proprietary firmware and factory assets are not committed.

The runtime selects the table using the newly requested value relative to the last applied balance value. This retains direction-sensitive display duplicates during ordinary touchscreen edits and always queues the ordered pair `0xA5`, `0xA4`. The test sequence is `0 → -99 → 0 → +99 → 0 → -99 → +99` without a reset between steps.

## Scope and remaining validation

This is an original-OS-derived ROM-17 variation-1 displayed-value mapping, not evidence that the other Small Plate-family algorithms share this handler or coefficients. The V0.3 native test checks the complete live sequence through one plugin instance, per-channel audio restoration, all other existing control checks, and output bounds. Physical confirmation remains pending; V0.2 remains archived and unchanged.

## V0.3 candidate

- Product: `TROLLfx ASR10 PLATE V0.3`, VST ID `TRP2`, `playable:false`.
- Source commit: `4c9f8f0e30cac6422899ffbf4589c5367de26fcd`.
- Candidate directory: `force_plugin/dist/candidates/0.3.0-candidate-4e63f040fc90-20261130T050145.927432Z`.
- ARM32 SHA-256: `dc2f468a2c45e3d3371db401d16e431f619afdd1b68a4d526fe436c34d834911`.
- ARM64 SHA-256: `319a8f15f2afa6e6912469d69ba059f480cf3ed4e15bc36875e600471950f1c9`.
- SDK packaging, generated two-page skin, binary identity/ABI, complete package checksums, wet audio and the no-reset balance sequence all pass. V0.3 has not been installed or hardware-tested.
