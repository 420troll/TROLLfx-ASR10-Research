# TROLLfx ASR-10 ARR–50 V0.1 Windows build report

Date: 2026-12-04

## Source and build

- Requested base branch: `chatgpt/arr50-retro-v01`
- Requested base commit: `06153f5094745665dac26328f529822613e90b0b`
- Build source commit: `76ba91d7aee80a0d4f96935ff9c04674dc9bd07c` on `codex/arr50-v01-identity-2026-12-04`, derived directly from the requested pin.
- CMake: `ASR10_PC_FX_UNIT_50=ON`
- Requested target: `TrollfxASR10FXUnit50V101`
- Configuration: Windows x64 Release, Visual Studio 18 2026, MSVC 19.51.36260, Windows SDK 10.0.26100.0, VST3 SDK 3.8.0.
- Existing VST3 SDK source and local validated assets were reused. `SMTG_RUN_VST_VALIDATOR=OFF` for automatic post-build hooks; bounded validation ran manually.
- `FX_UNIT_FACTORY_ASSET_ROOT=C:/Users/Gamer/research/TROLLfx-Windows-VST/.tmp/asr10-factory-assets`
- `FX_UNIT_RUNTIME_ASSET_ROOT=C:\Users\Gamer\research\TROLLfx-Windows-VST\.tmp\asr10-factory-assets`

**Final build result: PASS, exit 0.** The target compiled, linked, and packaged. No compiler or linker errors remained in the final build.

### Build corrections

The requested base commit initially failed compilation for two independent reasons:

1. `fx_unit_editor_model.hpp:28` had the closing brace of `display_presets_available()` inside its trailing comment, causing MSVC `C2601` errors for subsequent local function definitions and a cascading parser failure.
2. `original_cpu_background.hpp:125` failed its `C2338` compile-time arithmetic assertion. Its ROM12 expected vector did not match the stated encoder expression. The test vector now uses a clamping input and the computed `0x38FFC0` result; the encoder calculation itself was not changed.

The follow-up commit also assigns the new product identity: package `TrollfxASR10ARR50V01`, class name `TROLLfx ASR-10 ARR-50 V0.1`, VST3 CID `8D21B9647C054F62A91E27F041525201`, and state magic `0x41525201`. The requested CMake build target remains unchanged. State loading continues to accept the previous V1.0 and V1.0.1 state magics. No DSP mappings were changed.

Nonfatal compiler warnings observed across the full build included MSVC `C4244`, `C4146`, `C4101`, `C4267`, and `C4018`. The VST3 SDK emitted `pwsh.exe`-not-found messages from packaging hooks; bundle generation still completed.

## Requested checks

All three Release check executables passed:

- `TrollfxFXUnitRegistryCheck`: 50 definitions, **674 mappings**, 197 variation/default sets.
- `TrollfxFXUnitSwitchCheck`: 100,000 ordered ownership handoffs; destruction remained on the control thread.
- `TrollfxFXUnitEditorCheck`: 50 algorithms, 674 controls, 78 pages, stable IDs, and legal endpoint/default roundtrips.

The V1.0.1 handoff states 670 mappings; the exact checked source reports and validates 674. The source registry was not altered to force the handoff count.

## VST3 validation

Validation ran in separate processes with a 30-second hard timeout, both before and after installation:

- General Tests: 19 passed, 0 failed.
- Single Precision (32 bit) Tests: 14 passed, 0 failed.
- Parameter scan: 878 host parameters; 49 `Captured Settings` selectors.
- Validator processed standard sample rates through 192 kHz and confirmed the local factory assets loaded.
- The General suite’s `Parameter Bypass persistence` check passed, exercising a VST3 save/restore roundtrip. The plugin accepts V1.0 and V1.0.1 state formats as well as ARR–50 V0.1.
- All editable controls are registered as host-automatable. The validator reported that not all sample-accurate points were read via `IParameterChanges`; current processing applies the last point per parameter per audio block. Thus host parameter exposure passed, while intra-block sample-accurate automation remains a limitation.
- The validator noted an unset output silence flag when the rendered buffer was silent; its processing test still passed. This flag behavior remains an issue to address separately.

The 49 visible `Captured Settings` selectors apply the current mapped display presets. They are not evidence that complete hidden factory variation states have been verified.

## Installation and preservation

Installed separately at:

`C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxASR10ARR50V01.vst3`

Module:

`C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxASR10ARR50V01.vst3\Contents\x86_64-win\TrollfxASR10ARR50V01.vst3`

- Module size: 1,305,088 bytes.
- SHA-256: `732cbc009460083fb10b17954000bf48e586b18dc73e2119141dc477b6ccef70`
- Installed bytes match the validated build artifact.
- New class ID is unique in the installed inventory. Existing FX Unit V1.0 (`...46585010`) and V1.0.1 (`...46585011`) bundles and IDs remain untouched.
- All 94 pre-existing VST3 bundles remain present after installation, including 10 AR11B and 10 AR12 bundles and all six prior FX Unit releases.

The aggregate VST3 Validator and these checks validate loading, metadata, registry/editor structure, ownership handoffs, processing, and a bypass-state roundtrip. They do not amount to Ableton listening approval or exhaustive per-effect audio testing. The retro editor, independent bus controls, and factory-sum bypass correction were not redesigned in this build.
