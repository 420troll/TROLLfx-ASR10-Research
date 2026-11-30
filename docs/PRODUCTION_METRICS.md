# Common Production Engine V1 — Measured Production Metrics

Updated: 2026-11-30. Source checkpoint: `7132ab734bc7a2ed8471773d5cce4f71fd48ea00`.

## Code size

| Measure | Previous ROOM V0.2 | Common ROOM compatibility build | Difference |
|---|---:|---:|---:|
| Duplicated per-effect package-provider source | 322 lines (161 + 161) | 34 wrapper lines + 159 shared-provider lines = 193 | 129 fewer total provider lines; duplicated validator removed |
| ARM32 VST binary | 506,176 bytes | 507,240 bytes | +1,064 bytes (+0.21%) |
| ARM64 VST binary | 595,600 bytes | 597,464 bytes | +1,864 bytes (+0.31%) |

Binary sizes come from the approved ROOM V0.2 archived package and the new immutable common ROOM build. SDK overlay/build inputs changed, so these figures are not an isolated linker-map attribution. No linker map was generated.

The standalone SMALL PLATE candidate built from the same source checkpoint is 496,984 bytes ARM32 and 587,480 bytes ARM64.

## Memory accounting per active plugin instance

`ES5510::DRAM_SIZE` is `1 << 20` **16-bit words**, not 32-bit words. The live DSP DRAM vector therefore occupies 2,097,152 bytes (2 MiB). The cached reset checkpoint contains another `std::vector<int16_t>` with the full 1,048,576-word DRAM image, also 2 MiB. The runtime's persistent DSP + reset-checkpoint DRAM is thus approximately 4 MiB per instance, before object state and host/plugin overhead.

Other known fixed storage includes a 32-point stereo interpolation history, a 1,024-entry scheduled-write array, and the backend's two-channel, 64-sample dry alignment ring (512 bytes of float storage). The shared adapter uses two 256-frame interleaved float arrays on the callback stack (4 KiB total). Other DSP registers, instruction and runtime-latch fields are comparatively small. Full process RSS/high-water was not instrumented.

The old reset implementation reopened and parsed the checkpoint into a temporary `State` whose DRAM vector is 2 MiB, in addition to the live 2 MiB DSP DRAM. The new implementation removes that temporary copy and all reset-time file I/O/allocation; it keeps the parsed checkpoint resident instead. It changes the old reset peak into a predictable roughly 4 MiB persistent DSP/checkpoint footprint. The earlier “4 MiB live DRAM” interpretation was incorrect; Codex 2's 2 MiB figure described live emulated DRAM only.

## Real-time and performance measurements

- `bash tools/audio_validation/test_factory_runtime.sh`: PASS. Allocation watcher observed zero allocation on cached reset, callback status, register-group scheduling and DSP processing paths.
- The same focused test emits GCC `-Wmismatched-new-delete` diagnostics because its test-only global `new` and `delete` replacements use `malloc` and `free`. This is not a confirmed production mismatch and has not been suppressed.
- No Force CPU utilization, cycle-per-frame, cache-miss or peak-memory measurement is available. No CPU optimization claim is made.
- The build validator reports ARM32/ARM64 ABI, dependencies and GLIBC ceilings for each candidate. Candidate-specific results are retained in each immutable release manifest.
