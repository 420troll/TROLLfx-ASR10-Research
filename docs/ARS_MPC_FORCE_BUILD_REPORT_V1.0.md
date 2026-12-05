# TROLLfx ARS MPC V1.0 — Akai Force Build Report

Build and side-by-side installation completed 2026-12-05.

## Build

- Plugin source baseline: `6572e038de630622756a4992e9c7f1811604cabe`
- Akai SDK: `4521c247a2deae30efb9e93d53fc8f9390c51e81`
- Target: VST2, ARM32 ARMv7 hard-float for the original Akai Force, plus ARM64 compatibility and native host-test builds.
- Factory asset index SHA-256: `8bbb71d362529d39f94305ec5c927cb7c93477eb6cdcf627afaf90de464b8267`
- SDK package validator: **PASS**, 0 errors, 0 warnings; ARM32 and ARM64 binaries and Retro ASR skin validated.
- UI: 50 effect choices, 874 total host parameters, 682 effect parameter mappings, seven touchscreen tabs. All 128 Q-Link assignments are unassigned.

## Regression and audio validation

- ARS MPC native binary suite: **PASS** for all 50 effects; finite, non-silent stereo output; effect switching; all 682 parameter mappings and endpoint round-trips; state recall; independent Dual Delay bus sends; no audio-callback allocations.
- SDK host simulator: **PASS**.
- Release-safety tests: **8/8 PASS**.
- The combined legacy regression wrapper stops at an existing `test_catalog.py` assertion that expects the base UI theme to be `cyan`; this branch's `force_plugin/ui.json` is `amber`. The ARS MPC-specific build, skin validator, and release-safety tests pass.
- Physical Force host scan and listening test: **not run**. The package is installed and checksum-verified; host reload is still required before it appears in the plugin list.

## Installed package

- Akai Force ARMv7 device path: `/media/SSD250g/VST2 Plugins/TROLLfx - VST - ARS MPC V1.0`
- Existing VST2 packages preserved; the target directory was absent before installation.
- Force-local factory asset index matched the build input hash. All packaged checksums passed before and after the copy.

## SHA-256

| Artifact | SHA-256 |
| --- | --- |
| ARM32 Force VST2 `ars-mpc-arm32.so` | `ff82709d6cb4caa9e41a2e1e2fa78c67f0d1047234cf31e7ce7c6dac348dfd2e` |
| ARM64 compatibility VST2 `ars-mpc-arm64.so` | `4700327a81f4cf12035f7b015d8eb624419913b2a8565f34f213094164fc48fa` |
| Native VST2 binary exercised by the test suite | `87176895d78e0e4417949fbd7f8e669e17a103d441e91acdeee7b07f479e46da` |
| Playable package archive `ars-mpc-1.0.0-playable.zip` | `7e1064c8e39aaa810056c0ef09577d5949a472c642c53e772ba745b1c57c2b47` |
| Binary-bound DSP verification report | `5be6313c2473660a9828d95e20ec287a88dd7ee6221b7d1dbda827ad36c62f94` |

The ARM32 and ARM64 hashes were also verified on the installed Force copy.
