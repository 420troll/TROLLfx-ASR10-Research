# ARR–50 V0.2 Windows build and validation report

Date: 2026-12-04

## Source and build

- Requested source branch: `chatgpt/arr50-retro-v02`
- Requested plugin source commit: `8056acd3d0b8c06ccaf8c122143f4febd7eeb1b3`
- Build configuration: Windows x64 Release, Visual Studio 18 2026 / MSVC 19.51.36260.0
- CMake option: `ASR10_PC_FX_UNIT_50=ON`
- Target: `TrollfxASR10FXUnit50V101`
- Local validated V0.1 factory and runtime assets reused. Automatic CMake VST3 validation remained disabled; bounded SDK validation was invoked manually.
- Result: target compiled and linked; no compiler errors. Build log warning counts: C4244 (125), C4101 (6), C4146 (4), C4267 (3), C4018 (1). The MSBuild post-build helper printed non-fatal messages because `pwsh.exe` is unavailable; this did not prevent target generation. The VST3 bundle was generated successfully.

## ROM08 portable regression investigation

The original `portable_all50` test failed at exit code 11 because its 10,000-point ROM08 center/width sweep expected width to be independent of center. The production encoder clips requested width to the legal range imposed by the center. A one-off diagnostic located the first disagreement at center 0, width 1: expected by the old test was `0x404`, while the encoder correctly emitted zero after the center-bound clamp.

`tests/test_portable_all50.cpp` now calculates that clamp independently and checks the resulting repeated-byte coefficient. All 10,000 combinations and the existing captured anchors remain tested. This is a test expectation correction only; no production source, parameter mapping, or DSP code changed. The corrected full portable suite passed all 5 CTest cases:

- `portable_parameter_state` — passed
- `portable_all50` — passed
- `portable_registry` — passed
- `original_cpu_background` — passed
- `rom09_rotor_runtime` — passed

## Structural, editor, and parameter checks

- `TrollfxFXUnitRegistryCheck`: passed — 50 definitions, 674 mappings, 197 variation/default sets.
- `TrollfxFXUnitSwitchCheck`: passed — 100,000 ordered ownership handoffs; destruction stayed on the control thread.
- `TrollfxFXUnitEditorCheck`: passed — 50 algorithms, 674 controls, 78 pages, stable IDs and endpoint/default round trips.
- Native Windows editor smoke check in Steinberg EditorHost passed. The V0.2 retro view rendered the rotary controls, independent Bus 1/2/3 send panels, and page navigation; page 1/2 to page 2/2 was exercised. The view displayed the factory-sum/no-extra-dry-mix label.
- Original pitch interpolation compile-time assertions for all 26 observed vectors and 24 factory predictions passed as part of the portable build.
- The six discrete decay table compile-time round-trip checks passed. The plug-in registers these decay controls as discrete string-list parameters; VST3 class scan found 878 host parameters in total.

## State and audio validation scope

The SDK validator passed state transitions in 32-bit and 64-bit process configurations, bypass persistence, processing, silence flags, and silence processing. The plug-in supports 32-bit audio only; the validator reports 64-bit processing as unsupported. Extended bounded validation completed 537 tests with zero failures. The standard bounded validation completed 47 tests with zero failures. The installed copy repeated the extended check with 537 passed and zero failed.

The source path was reviewed for raw factory state handling: exact raw aliases are selected on variation recall where available, are synchronized to the selected controller, and are serialized alongside display values and restored with validity/display checks. However, no separate test decoded a plug-in state stream and asserted exact raw-alias retention across a variation change, effect switch, and serialization round trip. The SDK's state-transition test passed but does not establish that specific raw-alias sequence.

The source reports 32 samples of controller latency and captures input before writing output, including in-place buffers. The SDK validator passed processing, bypass and silence checks. No separate sample-accurate audio latency measurement or active-DSP in-place audio measurement was run. These remain bounded listening/host verification items, not build failures.

The validator also intentionally probes unsupported sample rates (384 kHz, 1234.568 Hz, and 1234567.8 Hz); the plug-in rejects those setups as expected, and the validator suites still pass.

## Artifact and installation

- Bundle: `TrollfxASR10ARR50V02.vst3`
- Installed at: `C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxASR10ARR50V02.vst3`
- Installed module: `Contents\x86_64-win\TrollfxASR10ARR50V02.vst3`
- Installed module SHA-256: `4CC5EA361B3ABFB6CFAB02BEAADA67F6545815D34177C8BD8BA0522826A74A79`
- Class name: `TROLLfx ASR-10 ARR-50 V0.2`
- Class ID: `8D21B9647C054F62A91E27F041525203` (unique among the installed modules)
- Class version: `0.2.0`
- Preservation: 95 bundles were present before installation; after installing this side-by-side bundle there are 96. The install check found the same 95 pre-existing bundle directories afterward; all 143 moduleinfo and standard-path module files captured in the pre-install snapshot retained their hashes. Installation copied the new bundle to a destination that did not exist beforehand.

One pre-existing unrelated class-ID collision remains between the already installed `TrollfxASR10ChorRevDdlV05.vst3` and `TrollfxASR10ChorRevDdlV051.vst3`; neither bundle was changed. The new ARR–50 V0.2 class ID does not collide.

Metadata note: the VST3 class reports version `0.2.0` and the class name identifies V0.2, while generated top-level `moduleinfo.json` package metadata still says `0.1.0` from the shared CMake project version. This did not block scanning or validation, but should be aligned before a final release package.

## Build branch

This report and the ROM08 test-only assertion correction are published on `codex/arr50-v02-build-report-2026-12-04`, based on the requested source commit. The installed binary was built from exactly `8056acd3d0b8c06ccaf8c122143f4febd7eeb1b3`; the build-report branch changes only the portable test expectation and adds this report.

No Ableton listening test was performed; the user will do that.
