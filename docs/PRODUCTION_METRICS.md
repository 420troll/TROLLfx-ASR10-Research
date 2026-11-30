# Common Production Engine V1 — Measured Production Metrics

Updated: 2026-11-30. Source checkpoint: `832b9c3ad39356c454895764645edbf86f41a1ca` for the approved binaries; current M3 source changes are tracked on `feature/common-production-engine-v1`.

## Code size

| Measure | Previous ROOM V0.2 | Common ROOM compatibility build | Difference |
|---|---:|---:|---:|
| Duplicated per-effect package-provider source | 322 lines (161 + 161) | 34 wrapper lines + 159 shared-provider lines = 193 | 129 fewer total provider lines; duplicated validator removed |
| ARM32 VST binary | 506,176 bytes | 507,240 bytes | +1,064 bytes (+0.21%) |
| ARM64 VST binary | 595,600 bytes | 597,464 bytes | +1,864 bytes (+0.31%) |

Binary sizes come from the approved ROOM V0.2 archived package and the new immutable common ROOM build. SDK overlay/build inputs changed, so these figures are not an isolated linker-map attribution. No linker map was generated.

The standalone SMALL PLATE candidate built from the same source checkpoint is 496,984 bytes ARM32 and 587,480 bytes ARM64.

## Memory accounting per active plugin instance

`ES5510::DRAM_SIZE` is `1 << 20` **16-bit words**, not 32-bit words. The live DSP DRAM vector therefore occupies 2,097,152 bytes (2 MiB). The immutable factory reset checkpoint contains another 2 MiB DRAM image. Validated generic package instances now share that snapshot by checkpoint path/hash/program identity using a weak cache loaded only on the non-real-time prepare path. Each instance still owns independent mutable DSP state and 2 MiB DRAM. For N concurrent instances of the same validated package, the main DRAM cost is therefore approximately `2 MiB * N + 2 MiB` shared snapshot, versus `4 MiB * N` before sharing; the first instance sees no reduction, while each additional instance avoids a duplicate snapshot. Legacy un-hashed `EffectPackage` loads are intentionally not placed in the shared cache. The weak cache does not keep a snapshot alive after all instances release it.

Other known fixed storage includes a 32-point stereo interpolation history, a 1,024-entry scheduled-write array, and the backend's two-channel, 64-sample dry alignment ring (512 bytes of float storage). The shared adapter uses two 256-frame interleaved float arrays on the callback stack (4 KiB total). Other DSP registers, instruction and runtime-latch fields are comparatively small. Full process RSS/high-water was not instrumented.

The old reset implementation reopened and parsed the checkpoint into a temporary `State` whose DRAM vector is 2 MiB, in addition to the live 2 MiB DSP DRAM. The current implementation parses on prepare/load, retains or shares the immutable snapshot, and reset copies it into the instance DRAM without file I/O, locking or allocation. One instance still accounts for roughly 4 MiB persistent DSP/checkpoint DRAM; sharing improves the multi-instance case. The earlier “4 MiB live DRAM” interpretation was incorrect; the 2 MiB figure describes live emulated DRAM only.

## Real-time and performance measurements

ROOM and SMALL PLATE now share the host-independent `EffectController`
lifecycle; existing mapping functions and write scheduling were extracted to
portable sources without changing their algorithms. Stable definition IDs
dispatch through `std::string_view`. This source checkpoint has passed focused
GCC/runtime validation; no new ARM binary, full-plugin size, or target CPU
measurement is claimed for it. The generic factory-program fallback was added
for effects with no controller mapping; a host GCC static-archive smoke build
of the current core is 195 KiB, which is not comparable to the SDK ARM package
sizes below. CMake/MSVC and Akai SDK package builds remain unavailable in this
container.

- `bash tools/audio_validation/test_factory_runtime.sh`: PASS. Allocation watcher observed zero allocation on cached reset, callback status, register-group scheduling and DSP processing paths.
- The focused runtime test compiles and passes with ES5510 diagnostics both enabled (research default) and disabled (plugin-builder setting). This checks that the switch preserves tested runtime behavior; it is not a full ARM package rebuild or Force CPU measurement.
- An `-O2` x86-64 object-only comparison of `src/es5510.cpp` measured 34,366 text bytes with diagnostics enabled and 26,022 with diagnostics disabled (8,344 fewer text bytes, 24.3% of this translation unit); BSS fell from 40 bytes to 0. `run_frame()` fell from 8,007 to 4,338 bytes. This is compiler/host-specific object evidence, not whole-plugin size, ARM32 or Force performance data.
- With diagnostics off, an earlier `-O2` x86-64 object-only comparison of `src/es5510_factory_runtime.cpp` measured 35,084 text bytes with `TROLLFX_ENABLE_HALL_DECAY_COMPAT=1` and 27,695 with it disabled (7,389 fewer text bytes, 21.1% of that translation unit). Across the two objects, text fell by 15,733 bytes (about 22.7%).
- After compiling HALL-only status/event generations and startup-resolution state out of non-HALL builds, the same `-O2` x86-64 runtime translation unit measured 44,148 text bytes with compatibility on and 35,845 with it off (8,303 fewer text bytes, 18.8% of the compatibility-on object). `sizeof(RuntimeStatus)` is 120 bytes with compatibility enabled and 96 bytes disabled; compact real-time status remains 48 bytes in both modes. These host object/header measurements are from the later source revision, not whole-plugin or target performance.
- These comparisons isolate the code-size effect of compile switches; they do not measure a complete plugin, RAM/DRAM footprint, or Force CPU utilization.
- The same focused test emits GCC `-Wmismatched-new-delete` diagnostics because its test-only global `new` and `delete` replacements use `malloc` and `free`. This is not a confirmed production mismatch and has not been suppressed.
- No Force CPU utilization, cycle-per-frame, cache-miss or peak-memory measurement is available. No CPU optimization claim is made.
- The build validator reports ARM32/ARM64 ABI, dependencies and GLIBC ceilings for each candidate. Candidate-specific results are retained in each immutable release manifest.

## Latest ROOM and SMALL PLATE candidates

| Candidate | ARM32 | ARM64 | Focused native audio | Package / GUI |
|---|---:|---:|---|---|
| ROOM Shared V0.2 (`TRR3`) | 507,256 bytes; SHA-256 `505744a29d9a772ef43d1d1f06e8116e2bff693b30dd0cd56cf7cf03d0faf06c` | 597,480 bytes; SHA-256 `9b9e796ac9e6bfe2c7d993b477de633464fcaf2cd4ff6ffca67b82d8bb2b7da2` | PASS; all nine exposed parameters min/max, wet output and Mix comparison; peak 0.186327 | SDK PASS; one-page TUI with nine controls; all `SHA256SUMS` entries pass |
| SMALL PLATE V0.2 (`TRP1`) | 504,872 bytes; SHA-256 `94375aa3eaa8e74108d57667a9a1fd771b7281e9438d1348a977d754f93acab7` | 595,880 bytes; SHA-256 `8db4274efb0fb804781aac74601654b6e2d44c646d85a94b793d10bfc7f7dd80` | PASS; all 12 DSP controls produce measured deltas, wet output and Mix response; peak 0.259014 | SDK PASS; two tabs, 13 valid handles; all `SHA256SUMS` entries pass |

Both manifests are bound to source `832b9c3ad39356c454895764645edbf86f41a1ca` and retain `playable:false`. These are experimental mapping/audio checks, not physical approval or proof of original Ensoniq fidelity.

The two packages were installed on the Force in separate directories. Post-install package checksum validation passed for every manifest entry; ARM32 hashes match the values in the table. One authorized `acvs.service` restart returned active, and the device reconnected over SSH. The user has now confirmed physical hardware PASS for both plugins and reports all parameters visible and working; see `docs/HARDWARE_APPROVED_RELEASES.md` for exact approval records. No CPU/RSS profiling was performed as part of listening approval.

## Host runtime CPU baseline

The existing `tools/audio_validation/benchmark_factory_runtime.sh` rendered 48,000 host frames in `Experimental48000` mode using variable callback blocks (1, 7, 64, 128, 256, 512 and 1,024 frames). Results on the current WSL development host:

| Profile | Checkpoint | Wall time | Throughput | Output RMS / peak |
|---|---|---:|---:|---|
| HALL | private `ROM-01-HALL-REVERB/state.esp` | 0.088185 s | 11.34x real time | 0.234859 / 0.379028 |
| ROM-02 44KHZ REVERB | validated package `run-checkpoint.esp` (SHA-256 `12e34452bd0c1b1285483b36a9b3a0ada02a24e18dd1fc9ca46933bc6428e2cd`) | 0.0461354 s | 21.68x real time | 0.176763 / 0.25 |

These are single-run host baselines, not Force CPU measurements and not a before/after optimization comparison. The first attempt with a legacy ROM-02 snapshot failed because it contains 89 active program words while the 44.1 kHz production package is 60 words; the corrected benchmark used the validated package's 60-word RUN checkpoint. No memory or runtime code was changed by this measurement.
