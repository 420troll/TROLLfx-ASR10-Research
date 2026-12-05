# ARR–50 V0.3 Windows build and installation report

Date: 2026-12-04

## Source and build

- Repository: `420troll/TROLLfx-ASR10-Research`
- Source branch: `chatgpt/arr50-retro-v03`
- Exact source commit: `46fa15cd93e026122160142babf1471a434b69cf`
- Build: Windows x64 Release, Visual Studio 18 2026 / MSVC, Windows SDK 10.0.26100.0
- CMake: `ASR10_PC_FX_UNIT_50=ON`
- Target: `TrollfxASR10FXUnit50V101`
- Assets: existing validated local factory assets; private assets were not copied into the repository.

A narrow CMake change scopes project version `0.3.0` to the ARR–50 target. This aligns the generated package metadata with the V0.3 class version without changing metadata for other targets. No DSP source or parameter calculation was changed.

## Results

The VST3 target compiled and linked. The bundle reports package `TrollfxASR10ARR50V03`, package and class version `0.3.0`, class name `TROLLfx ASR-10 ARR-50 V0.3`, and class ID `8D21B9647C054F62A91E27F041525205`. The class ID was absent from all 96 existing installed bundles.

The following checks passed:

- Portable Release CTest: **5/5** (`portable_parameter_state`, `portable_all50`, `portable_registry`, `original_cpu_background`, `rom09_rotor_runtime`).
- `TrollfxFXUnitRegistryCheck`, `TrollfxFXUnitSwitchCheck`, and `TrollfxFXUnitEditorCheck`: passed. The checks report 50 definitions, 674 mappings, 78 pages, 144 raw-bank cases, 124 confirmed aliases, and no conflicting aliases. The switch check completed 100,000 ordered ownership handoffs.
- VST3 validator on the installed bundle: standard **47/47**, extended **537/537**, with zero failures; each invocation had a 90-second timeout.
- Direct VST3 component state round trip: after ROM07 variation 2 recall, center edit, and a ROM07→ROM08→ROM07 switch, serialized center `display=76/raw=97` and width `raw=15` were preserved; the restored V0.3 state stream matched the saved stream byte-for-byte.
- Dry path: the wrapper reports 32 samples and the impulse check measured 32 samples at 44.1, 48, and 96 kHz.
- Active-DSP in-place versus out-of-place: identical output (maximum absolute difference 0) over 2,048 frames with variable block sizes at 44.1, 48, and 96 kHz.
- Wet/dry and switching: 0% produced exact latency-aligned dry, including during ROM07→ROM08 switching. At 50%, output matched the aligned dry plus 100% effect output at equal weights with maximum error 0, both before and after switching. The 100% effect output differed from aligned dry, and 50%/100% settings survived the effect switch.
- Native editor: EditorHost opened the V0.3 editor. ROM14 displayed `0.78 s`; one wheel notch changed the value to `0.79 s`, an adjacent table position. The headless editor check also confirmed all 128 ROM14 seconds labels and both wheel directions across the discrete positions.

The probes loaded the existing local factory package and completed initialization. They exercised state bytes and audio output through the actual VST3 component; the wrapper does not expose a direct ES5510 GPR readback interface, so no GPR-register trace is claimed.

## Installation and preservation

Installed for Ableton at:

`C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxASR10ARR50V03.vst3`

The module SHA-256 is:

`7b83c12933ac5809985f11dbe33fe5f358960dfa4a01a15c8ddcd1d2ec832880`

Module size: 1,392,640 bytes. Bundle size: 1,647,650 bytes.

The installation now contains 97 bundles. Before installation, every file in the 96 existing bundles was hashed (476 files; 127,712,264 bytes). All 476 hashes and sizes remained unchanged after the V0.3 installation.

## Build diagnostics

There were no compiler errors in the successful product build. The build log contains four warnings in the ARR–50/editor compilation: three `C4267` size conversions and one `C4018` signed/unsigned comparison. The initial full dependency build also reported emulator-source warnings (`C4244` 125, `C4146` 4, and `C4101` 6) and intermediate-directory `MSB8028` warnings from reusing the V0.2 Windows build tree. A non-fatal post-build helper message reported that `pwsh.exe` was unavailable; the bundle and V0.3 `moduleinfo.json` were still generated and verified.

The first fresh CMake configure attempt failed in the compiler-identification scratch build with `C1083: Cannot open source file: 'CMakeCCompilerId.c'`. Reusing the existing validated Windows configuration with corrected source/build paths configured successfully. A later relink attempt while another EditorHost process was running returned `LINK : fatal error LNK1104: cannot open file 'C:\Users\Gamer\ARR50-WINDOWS-BUILD-V03-20261204\build-windows-reuse\VST3\Release\TrollfxASR10ARR50V03.vst3\Contents\x86_64-win\TrollfxASR10ARR50V03.vst3'`. I left that process untouched. The previously linked build artifact and installed module have identical SHA-256 values, and the installed module passed the validator and direct component probes above.

## Listening status

This is an experimental listening candidate. Build and bounded loading validation are complete; listening and approval remain with the user.
