# ROM37 Proportional-Headroom Listening Candidate — Windows Build

Date: 2026-12-05  
Repository: `420troll/TROLLfx-ASR10-Research`  
Requested branch: `chatgpt/rom37-proportional-headroom-v01`  
Exact source commit: `dfe636a494701a06dad1d63dbc9b17b643c27ce9`

## Build and identity

- Windows x64 Release; Visual Studio 18 2026, MSVC 19.51.36260, Windows SDK 10.0.26100.
- `ASR10_PC_EXPERIMENTAL10=ON`; validated local factory assets were supplied as both factory and runtime roots. Only the ROM37 listening target was built.
- Target: `TrollfxASR10Rom37HeadroomTest`.
- Build result: success, exit code 0. No compiler, linker or MSBuild errors.
- A temporary, local CMake target overlay generated a separate package/class identity without editing DSP, parameter mappings or the pinned source. The overlay was removed after the build.
- VST3 package: `TrollfxASR10Rom37HeadroomTest`, version `0.1.0`.
- Display name: `TROLLfx AR ROM37 Headroom Test`.
- Unique class ID: `8D21B9647C054F62A91E273748525431`; checked against the 97 installed bundles before installation.
- Module size: 926,720 bytes.
- Installed module SHA-256: `4694f92a03e3f7c18315441e5edb8268f378c9eb1ee815f3b6bad092169de2a2`.

## Validation

- C++ numerical regression compiled with `g++ -std=c++17 -O2 -fsanitize=undefined` and passed: **881,280 vectors**; 661,824 bypassed the adjustment and 219,435 produced changed outputs (the remaining active points were unchanged numerically).
- Steinberg VST3 standard validator completed within its 90-second bound: **47 tests passed, 0 failed**. Its probes at 384 kHz, 1,234.568 Hz and 1,234,567.8 Hz were rejected by `setupProcessing`, as expected.
- No extended validator or lengthy audio comparison was run. This is an experimental listening candidate, not an approved production release.

The Windows build log contains 136 nonfatal MSVC warnings: 125 C4244, 4 C4146, 6 C4101 and 1 C4267. Most are in the existing Musashi/emulator sources; C4267 is in `fx_unit_editor_model.hpp`. The CMake packaging hook also printed that `pwsh.exe` was unavailable, but it produced the bundle and the validator passed.

## Installation

Installed side-by-side at:

`C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxASR10Rom37HeadroomTest.vst3`

The VST3 folder contained 97 bundles before installation and 98 afterward. The install script confirmed the sole addition was this new bundle and that the installed module hash matches the build artifact. Existing plugins were preserved. Ableton itself was not launched; the user will perform the DAW listening test.

No additional firmware research or DSP redesign was performed.
