# Codex 2 — Common Engine V1 Integration Handoff

Date: 2026-11-30. Latest source checkpoint: `6de360979f8c906068a588b02edded78ff251b83` on `feature/common-production-engine-v1` (initial architecture checkpoint `7132ab734bc7a2ed8471773d5cce4f71fd48ea00`). The generic program-only batch fallback is documented in `PROGRAM_ONLY_BATCH_PIPELINE.md`.

## Stable interfaces available now

- `FactoryPackageProvider` accepts an immutable `FactoryIdentity`, validates the private external package index and package files, and returns a `ValidatedEffectPackage`. Construct/prepare it off the audio thread. See `force_plugin/src/FactoryPackageProvider.h` and `.cpp`.
- `FactoryRuntime::loadEffect(const ValidatedEffectPackage&, RateMode::FactoryReference)` establishes a per-instance ES5510 program/checkpoint and queues the ordered factory initialization schedule. Do not share one runtime or delay RAM between plugin instances.
- `FactoryRuntime::setRegisterGroup(writes, count, frame)` queues one atomic ordered register group. Keep its register addresses, group ordering and dependencies effect-specific. The call is bounded and does not allocate.
- `FactoryRuntime::processStereo(...)` is the current host-rate/factory-rate bridge. Its linear resampler and latency behavior are compatibility behavior; do not alter them during initial effect integration.
- `trollfx::es5510::process_stereo_insert(...)` in `include/trollfx/stereo_insert_adapter.hpp` is the common allocation-free stereo host adapter. It uses fixed stack chunks, the existing latency-aligned dry ring and host wet/dry mix. It fails closed to silence when the runtime cannot render.
- `force_plugin/VST_ID_REGISTRY.json` records reserved four-character VST2 IDs. Allocate a new unique ID before making a separate plugin target.

These interfaces are suitable for beginning integration. Codex 2 and Codex 3 are currently paused; no new effect migration is requested now. Use ROM-04 V0.7's own program, checkpoint, factory rate and routing evidence; its 0x48 serial mode and input override must not be copied as assumptions.

## Adding an effect

1. Identify the factory slot, variation, active microprogram hash/word count, factory sample rate, checkpoint, serial route and ordered init schedule from the validated private package. Do not place proprietary payloads in public Git.
2. Add an immutable identity to `force_plugin/src/<Effect>PackageProvider.*`, or use the common provider directly as SMALL PLATE does.
3. Implement a small backend owning its own `FactoryRuntime`, validated provider, fixed dry ring and atomics. In `prepare`, validate host rate and load the package. Keep disk reads and package validation out of audio callbacks.
4. Implement the SDK plugin with stable parameter IDs and manually explicit effect-specific mapping functions. Queue ordered groups and track applied write generations; do not infer that a queued write has executed.
5. Add `force_plugin/<effect>/plugin.json` and `ui.json`, a definition JSON conforming to `force_plugin/effect-definitions/schema-v1.json`, and a unique ID registry entry.
6. Add a focused builder modeled on `force_plugin/tools/build_room_v02.py` or `force_plugin/tools/build_small_plate_v01.py`. Build native, ARM32 and ARM64, generate the SDK skin, validate identity/ABI/resources, and perform a deterministic audio smoke test.
7. The builder creates an immutable `playable:false` experimental candidate. It does not install or restart a Force.

## Build commands

```sh
python3 force_plugin/tools/build_room_v02.py --sdk /mnt/c/Users/Gamer/research/AkaiForceSDK --toolchain auto --no-zip
python3 force_plugin/tools/build_small_plate_v01.py --sdk /mnt/c/Users/Gamer/research/AkaiForceSDK --toolchain auto
bash tools/audio_validation/test_factory_runtime.sh
```

## Boundaries and unfinished work

The package-provider, runtime load, ordered scheduling, processing and stereo adapter contracts are stable enough to begin integration. ROOM Shared and SMALL PLATE V0.2 are user-approved on Force; see `HARDWARE_APPROVED_RELEASES.md`. ROOM and SMALL PLATE VST parameter registration and touchscreen page generation consume `effect-definitions/*.json` through `generate_ui_from_definition.py`; the batch tool emits a build plan. DSP register mapping algorithms remain effect-specific C++ and are not generated. Non-HALL plugin builders set `TROLLFX_ENABLE_HALL_DECAY_COMPAT=0` to compile out HALL edit APIs/startup recovery, while the HALL collection build and research default retain them. Plugin builders also set `TROLLFX_ENABLE_ES5510_DIAGNOSTICS=0`. HALL status/event storage and some lightweight research fields remain shared. These cleanups do not block isolated effect integration if mappings stay effect-specific and callbacks use the RT-safe interfaces above.

## Current validation candidates

ROOM compatibility: `TROLLfx ASR10 ROOM Shared V0.2`, ID `TRR3`, source `832b9c3ad39356c454895764645edbf86f41a1ca`, candidate directory `force_plugin/dist/candidates/0.2.0-candidate-19d01a164856-20261130T021128.394437Z`, ARM32 SHA-256 `505744a29d9a772ef43d1d1f06e8116e2bff693b30dd0cd56cf7cf03d0faf06c`.

SMALL PLATE: `TROLLfx ASR10 PLATE V0.2`, ID `TRP1`, same source commit, candidate directory `force_plugin/dist/candidates/0.2.0-candidate-b01c7d358741-20261130T021333.135105Z`, ARM32 SHA-256 `94375aa3eaa8e74108d57667a9a1fd771b7281e9438d1348a977d754f93acab7`. Its non-anchor mappings remain provisional relative to original firmware. The user physically tested this and ROOM Shared V0.2 and approved both; they are tagged and archived as documented in `docs/HARDWARE_APPROVED_RELEASES.md`. Candidate package classification remains experimental (`playable:false`).

## Effect definition and generation interface

Use `force_plugin/effect-definitions/schema-v1.json` and `force_plugin/tools/generate_ui_from_definition.py`. The current definition supplies plugin product/UID, factory identity, runtime identity, parameter display ranges/defaults, registration kind/ranges, evidence notes, and ordered touchscreen page membership. The generator checks it against plugin metadata and the VST ID registry, then emits the SDK `ui.json` input and `register_parameters()` C++ header. ROOM and SMALL PLATE are the reference examples. The current schema does not generate effect-specific register mapping algorithms; those remain explicit C++ until dependency/group metadata is defined and validated. Approved package binaries were not regenerated after this infrastructure change.

## Generic program-only batch fallback

For algorithms without a production mapping, use [`PROGRAM_ONLY_BATCH_PIPELINE.md`](PROGRAM_ONLY_BATCH_PIPELINE.md). It generates an individual target from each validated slot identity, uses `FactoryProgramController`, exposes only host Mix, and keeps generation/build/package/install separate. The native Linux audio smoke passed against all 50 validated local package identities. ARM SDK candidates remain pending the pinned Akai SDK and cross toolchain. This fallback makes no claim of DSP-parameter completeness or physical approval.
