# TROLLfx ARS MPC V1.0 — Windows build report

- **Requested source:** `release/ars-mpc-v1.0` at `2873d84f7d340ea7eda7c2061f0847860630c830`
- **Configuration:** Windows x64 Release; `ASR10_PC_FX_UNIT_50=ON`; validated private factory/runtime assets; cached VST3 SDK/toolchain
- **Target:** `TrollfxASR10FXUnit50V101`
- **Result:** built and linked successfully; no compiler or linker errors
- **Descriptor:** `TrollfxARSMPC.vst3`, version `1.0.0`; class `TROLLfx ARS MPC V1.0`; CID `8D21B9647C054F62A91E27F041525301`
- **Registry:** 50 effects, 682 parameter mappings

## Validation

- Windows registry check: pass, 50 definitions / 682 mappings / 197 variation and default sets.
- Switching check: pass, 100,000 ordered ownership handoffs; destruction remained on the control thread.
- Editor check: pass, 50 effects / 682 controls / 78 pages; 13,005 legal pitch encodings and stable-ID/default/endpoint checks.
- Portable CTest: 5/5 passed (`portable_parameter_state`, `portable_all50`, `portable_registry`, `original_cpu_background`, `rom09_rotor_runtime`). The pinned test had a stale expected mapping count of 674; for this run only, the local assertion and output string were temporarily updated to 682, matching the registry and requested release. That test-only edit was restored and is not part of the release source or this report commit.
- ROM37 proportional-headroom numerical regression: pass, 881,280 vectors (661,824 bypass and 219,435 adjusted vectors).
- Standard VST3 validator: pass, 47 tests passed / 0 failed (run on the final rebuilt artifact).
- Bounded host probe: pass. State byte roundtrip, ROM12 variation smoke, ROM37 processing smoke, dry latency (32 frames at 44.1/48/96 kHz), exact in-place/out-of-place match, wet/dry and effect-switch smoke passed. Legacy migration used transformed schema fixtures, not states captured from earlier plugin binaries.

## Install and artifact

- **Installed bundle:** `C:\Users\Gamer\AppData\Local\Programs\Common\VST3\TrollfxARSMPC.vst3`
- **Windows module SHA-256:** `359c9b927987228a522c776ece55582f5954b1ed6a0fa6db8d5df5c675101900`
- **Module size:** 1,398,272 bytes
- All other 98 bundle directories were retained; active VST3 directory count remains 99. A pre-existing bundle with the same package identity was replaced only after its full bundle was archived at `C:\Users\Gamer\AppData\Local\Programs\Common\VST3-archive\ARS-MPC\TrollfxARSMPC.prebuild-031fc927.vst3` (old module SHA-256 `031fc92774a5b78c8a42a3f079be173b9cc1d848358eeefa24653ead1888885b`).

## Build notes

There were no compile or link errors. In the full Windows build, MSVC emitted 125 C4244, 5 C4267, 1 C4018 and 6 C4101 warnings; MSBuild emitted 4 MSB8028 shared-intermediate-directory warnings. The final target rebuild emitted 3 C4267, 1 C4018 and 1 MSB8028 warning. The SDK post-build hook printed that `pwsh.exe` was unavailable (5 occurrences in the full build, once in the final rebuild); CMake still generated and packaged the VST3 successfully. Optional validator auto-run was disabled; the standard validator was run manually.
