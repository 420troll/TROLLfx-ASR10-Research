# ARR–50 V0.4 Windows Build Report

Date: 2026-12-04  
Repository: `420troll/TROLLfx-ASR10-Research`  
Requested source branch: `chatgpt/arr50-retro-v04`  
Exact source commit: `b71cc1aebc2a5e43a95baf19dfae5949f80d4062`

## Build

- Configuration: Windows x64 Release, `ASR10_PC_FX_UNIT_50=ON`.
- Target: `TrollfxASR10FXUnit50V101`.
- Existing validated local factory/runtime assets and the existing VST3 SDK/toolchain were used.
- Result: compiled, linked and packaged successfully. No compiler, linker or MSBuild errors.
- Bundle output: `C:\Users\Gamer\ARR50-WINDOWS-BUILD-V04-20261204\build-windows-reuse\VST3\Release\TrollfxASR10ARR50V04.vst3`.
- Module: `Contents\x86_64-win\TrollfxASR10ARR50V04.vst3`, 1,394,176 bytes.
- Module SHA-256: `c2ca6e6a3fd651ebd1db892292e27bfaa88fc6867fe7c8308e9c3de15f84fc6d`.
- Package identity: `TrollfxASR10ARR50V04`, version `0.4.0`.
- Audio class: `TROLLfx ASR-10 ARR-50 V0.4`, class ID `8D21B9647C054F62A91E27F041525206`.

The aggregate Windows build emitted 141 nonfatal MSVC warnings: 125 C4244, 4 C4146, 6 C4101, 5 C4267 and 1 C4018, including warnings in the existing emulator and editor sources. Four MSB8028 warnings were caused by shared intermediate directories in the reused build tree. The CMake post-build hook also printed that `pwsh.exe` was unavailable; the requested target still completed and produced the bundle.

## Validation

- Portable Release regression suite: **5/5 CTest tests passed** (`portable_parameter_state`, `portable_all50`, `portable_registry`, `original_cpu_background`, `rom09_rotor_runtime`), 1.30 seconds total.
- Structural checks passed: 50 effect definitions, 674 mappings, 197 variation/default sets; 100,000 ordered ownership handoffs; 144 raw-bank cases with 124 confirmed aliases and no conflicts; 13,005 legal pitch-domain encodings; 50 algorithms/674 controls/78 pages with stable IDs and endpoint/default roundtrips.
- VST3 SDK validator: standard **47/47 passed**; extended **537/537 passed**. Its deliberately invalid sample-rate probes (384 kHz, 1,234.568 Hz and 1,234,567.8 Hz) were rejected by `setupProcessing` as expected.
- VST3 host state probe: V0.3 raw state (`0x41525204`) migrated to V0.4 (`0x41525206`). Four earlier schemas (`0x41525203`, `0x41525201`, `0x46585012`, `0x46585011`) also migrated. Legacy ROM04/ROM05 secondary sends became zero; unrelated sends survived; V0.4 secondary send values 62/74 survived save/restore.
- ROM04/ROM05 send audio check: primary-only, secondary-only, both and zero-send renders were distinct for both slots. Primary-vs-secondary L1 differences were 1,038.25 (ROM04) and 1,141.87 (ROM05); combined-vs-primary differences were 3,201.14 and 3,421.54 respectively.
- V0.3 output comparison: the 47 effects outside ROM04, ROM05 and ROM37 matched exactly for 2,048 frames per effect at 48 kHz (maximum absolute difference 0.0, tolerance 1e-6).
- Reproduced the prior V0.3 host checks on V0.4: ROM14 decay labels and all 256 discrete wheel steps passed; ROM07 raw-state save/restore and effect switching passed; reported and measured dry latency was 32 samples at 44.1/48/96 kHz; active in-place/out-of-place output matched exactly at all three rates; 0/50/100% Wet/Dry checks and Wet/Dry persistence through ROM07→ROM08 switching passed, including exact dry through switching.
- ROM37 reflection’s compile-time vectors and boundary assertions compiled. The handoff’s required 600,000-frame comparison against guarded V0.3 and the unguarded reference, using the private replay inputs and wider center/width/feedback matrix, was **not run**: the referenced local private replay set was unavailable/empty. No audio result or silicon-fidelity claim is made for the reflection change.

## Installation decision

**Not installed.** The V0.4 release handoff says to install only if its full gate passes and specifically requires the ROM37 private replay comparison. That required input set was unavailable, so the validation gate is incomplete. No V0.4 bundle is present in Ableton’s VST3 directory. The directory still contains all **97** pre-existing bundles; no prior bundle was changed or removed.

After the ROM37 replay set is supplied and that required comparison passes, the intended side-by-side destination is:

`C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxASR10ARR50V04.vst3`

Build logs and the temporary host probe were kept in the local V0.4 build workspace; the product source at the exact requested commit was not modified.
