# Codex 2 — Common Engine V1 Integration Handoff

Date: 2026-11-30. Published source checkpoint: `7132ab734bc7a2ed8471773d5cce4f71fd48ea00` on `feature/common-production-engine-v1`.

## Stable interfaces available now

- `FactoryPackageProvider` accepts an immutable `FactoryIdentity`, validates the private external package index and package files, and returns a `ValidatedEffectPackage`. Construct/prepare it off the audio thread. See `force_plugin/src/FactoryPackageProvider.h` and `.cpp`.
- `FactoryRuntime::loadEffect(const ValidatedEffectPackage&, RateMode::FactoryReference)` establishes a per-instance ES5510 program/checkpoint and queues the ordered factory initialization schedule. Do not share one runtime or delay RAM between plugin instances.
- `FactoryRuntime::setRegisterGroup(writes, count, frame)` queues one atomic ordered register group. Keep its register addresses, group ordering and dependencies effect-specific. The call is bounded and does not allocate.
- `FactoryRuntime::processStereo(...)` is the current host-rate/factory-rate bridge. Its linear resampler and latency behavior are compatibility behavior; do not alter them during initial effect integration.
- `trollfx::es5510::process_stereo_insert(...)` in `include/trollfx/stereo_insert_adapter.hpp` is the common allocation-free stereo host adapter. It uses fixed stack chunks, the existing latency-aligned dry ring and host wet/dry mix. It fails closed to silence when the runtime cannot render.
- `force_plugin/VST_ID_REGISTRY.json` records reserved four-character VST2 IDs. Allocate a new unique ID before making a separate plugin target.

These interfaces are suitable for beginning ROM-05 work. Use ROM-04 V0.7's own program, checkpoint, factory rate and routing evidence; its 0x48 serial mode and input override must not be copied as assumptions.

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

The package-provider, runtime load, ordered scheduling, processing and stereo adapter contracts are stable enough for Codex 2 to start. The VST parameter constructors and formatter code are still registered manually in each plugin; effect-definition JSON is descriptive and not yet the parameter-registration source of truth. Skin generation invokes the SDK generator but layouts are not generated from the effect definition. `es5510_factory_runtime.cpp` still carries HALL decay/editor APIs and legacy effect interfaces, and optional research diagnostics remain in the shared ES5510 source. These are production cleanup tasks, but they do not block an isolated ROM-05 integration if its mappings stay effect-specific and its callbacks use the RT-safe interfaces above.
