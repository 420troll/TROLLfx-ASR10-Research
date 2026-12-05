# TROLLfx ARS MPC V1.0 — Windows build report

Date: 2026-12-05

## Source and build

- Repository: `420troll/TROLLfx-ASR10-Research`; branch: `release/ars-mpc-v1.0`.
- Plugin source: [`2873d84f7d340ea7eda7c2061f0847860630c830`](https://github.com/420troll/TROLLfx-ASR10-Research/commit/2873d84f7d340ea7eda7c2061f0847860630c830).
- Windows x64 Release, Visual Studio 18 2026/MSVC; `ASR10_PC_FX_UNIT_50=ON`; target `TrollfxASR10FXUnit50V101`.
- Package `TrollfxARSMPC.vst3`, version `1.0.0`, display name `TROLLfx ARS MPC V1.0`, class ID `8D21B9647C054F62A91E27F041525301`.

## Results

- Portable Release CTest: **5/5 passed**. The all-50 regression had a stale 674-mapping expectation; its test-only correction to 682 is recorded in [`c2a489f`](https://github.com/420troll/TROLLfx-ASR10-Research/commit/c2a489f587f9dbf9f40cd95d2ac9ca442dd67458). The plugin module was built from the source commit above.
- Registry, editor, and switch checks passed: 50 effects, 682 mappings, 197 variation/default sets, 80 delay initialization words, and 100,000 ordered effect handoffs. ROM37 proportional-headroom regression passed **881,280 vectors**.
- Standard Steinberg VST3 Validator on the installed bundle: **47 passed, 0 failed**; module metadata validation passed. The scan found 886 host parameters. The plug-in reports 64-bit audio processing as unsupported.
- Direct VST3 host checks passed for raw-state round-trip, legacy delay-send migration, ROM12 four-variation smoke, ROM37 processing, 32-sample latency at 44.1/48/96 kHz, in-place equivalence, wet/dry behavior, and effect switching.

## Installation

- Installed at `C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxARSMPC.vst3`.
- SHA-256 of `Contents\x86_64-win\TrollfxARSMPC.vst3`: `359c9b927987228a522c776ece55582f5954b1ed6a0fa6db8d5df5c675101900`.
- Installed bundle count is **99** (98 before installation). All **486 files** in the previous bundles retained their original sizes and SHA-256 hashes.

This report records build and bounded validation results; it does not claim exhaustive listening or physical silicon fidelity.
