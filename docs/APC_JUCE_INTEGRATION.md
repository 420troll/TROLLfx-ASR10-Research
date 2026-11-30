# Audio Plugin Coder (APC) / JUCE Integration

The portable engine and standalone ROOM controller live on branch
`feature/common-production-engine-v1`. This source is shared with the Akai SDK
build; APC should link it from this repository rather than copy or fork DSP
files. Hardware-approved plugin packages and their archived binaries are not
part of the portable build and remain unchanged.

## Build the portable target

The isolated CMake project does not configure the emulator GUI, SDL, MIDI,
Akai SDK, JUCE or audio-device backends:

```sh
cmake -S portable -B build/portable -DCMAKE_BUILD_TYPE=Release
cmake --build build/portable --config Release
cmake --install build/portable --prefix install/portable
```

Windows x64 with Visual Studio 2022/MSVC:

```powershell
cmake -S portable -B build\portable-msvc -G "Visual Studio 17 2022" -A x64
cmake --build build\portable-msvc --config Release
```

The exported target is `trollfx::es5510`; the build-tree alias has the same
name. It requires C++17 and the standard thread support library. The portable
core is built with research diagnostics and legacy collection-only HALL editor
compatibility disabled. `-DTROLLFX_CORE_HALL_DECAY_COMPAT=ON` is available for
the historical HALL collection build.

Linux validation in this environment used GCC syntax/behavior checks. CMake and
MSVC are not installed here, so the CMake configure and Windows compiler runs
remain to be completed by APC/Windows CI. No Windows compatibility claim is
based on an MSVC build from this worktree.

## Controller contract

`include/trollfx/effect_controller.hpp` defines the common portable lifecycle.
`RoomEffectController` and `SmallPlateEffectController` implement it while
retaining typed enum overloads for the Akai wrappers. APC can hold an
`EffectController&` and forward stable parameter ID strings from the
authoritative effect definition. Dispatch uses `std::string_view` and does
not allocate. The headers contain no Akai, JUCE, GUI or platform-specific
header. Each controller instance owns its runtime,
scheduling generations, mix state and dry alignment ring. ROOM calls the
existing implementations in `es5510_room_v02_mappings.hpp`; SMALL PLATE calls
the existing implementations in `es5510_small_plate_mappings.hpp`. Register
destinations, ordered groups, directional DECAY selection and mapping formulas
were moved without reinterpretation.

For a validated factory slot that has no reviewed parameter mapping yet,
`FactoryProgramController` supplies the same lifecycle and processes the
factory program with stereo Mix only. It rejects every DSP parameter ID. This
lets a generated standalone target provide the original algorithm while
keeping unsupported editing unavailable; it is a generic runtime option, not
an assertion that each of the 50 packages has already passed slot-specific
audio acceptance.

Host lifecycle:

1. The host-specific package provider validates the factory package and
   produces a `ValidatedEffectPackage`. It must not fabricate validation flags.
2. Call `prepare(package, hostRate)` for the existing file-backed validated
   provider, or `prepare(package, immutableCheckpoint, hostRate)` when a host
   supplies a parsed checkpoint in memory. Preparation is off the audio thread.
3. Forward user values with `setParameter(stableId, value)` and wet Mix with
   `setMix(percent)`. IDs and units come from the effect definition. Unknown
   IDs and out-of-range values are rejected. Akai wrappers may use the typed
   enum overloads.
4. Call `process(twoChannelInput, twoChannelOutput, frames)` from the audio
   callback. The controller uses bounded register scheduling and the existing
   stereo insert adapter; it performs no callback allocation or blocking lock.
5. Call `reset()` at the host lifecycle boundary. It restores the prepared DSP
   checkpoint in place and re-arms user values for ordered reapplication.
6. `getRealtimeStatus()` is the compact callback-safe status view.

State chunks should store host parameter values by the stable IDs and units in
the effect definition. `portable_parameter_state.hpp` provides a deterministic
versioned binary `PortableEffectState` encoding bound to factory slot,
variation and factory program SHA-256. Serialization and deserialization may
allocate and therefore belong in host state callbacks outside audio processing.
The host remains responsible for applying restored values to its parameters and
forwarding them to the controller.

## Effect definitions and mappings

`force_plugin/effect-definitions/room-v02.json` and
`small-plate-v01.json` now declare stable parameter ID, range, default, units,
evidence, touchscreen placement and the mapping source/namespace/function,
direction sensitivity and input conversion. The generator validates that each
mapping source and function exists, then emits `kMappings` alongside parameter
registration. This is mapping provenance metadata; it does not generate or
alter DSP coefficients. The existing mapping source remains authoritative.

Generate and verify definitions:

```sh
python3 force_plugin/tools/generate_ui_from_definition.py \
  --definition force_plugin/effect-definitions/room-v02.json \
  --plugin force_plugin/plugin.json \
  --registry force_plugin/VST_ID_REGISTRY.json \
  --check-ui force_plugin/ui.json \
  --check-header force_plugin/src/room_parameters_generated.hpp
```

## Minimal source example

`examples/portable_engine_integration.cpp` compiles both common controller
paths without a plugin framework. It receives a validated package and
immutable checkpoint from its host, prepares an effect, edits a parameter, sets
Mix, processes a stereo block, resets, and serializes host controls separately.
For ROOM, the `RoomParameter` values are the documented integer display values.
For SMALL PLATE, `DecayTime` is passed in hundredths of a second, matching the
existing mapping function; other controls use their documented integer values.
APC should use this lifecycle from its JUCE processor while keeping JUCE
parameter objects, state tree, audio bus negotiation and GUI code in the VST3
wrapper.

The Akai ROOM and SMALL PLATE VST2 backends now only obtain validated packages
and forward lifecycle, parameter and audio calls. Their controller and effect
mapping algorithms are shared source, not APC copies.

## Current boundary and remaining work

- Complete in source: portable C++17 ES5510 static library target; common
  `EffectController` lifecycle; in-memory validated checkpoint initialization;
  ROOM and SMALL PLATE controller extraction; stable-ID dispatch and typed
  enums; shared effect mapping metadata;
  parameter-state serializer; both Akai wrappers delegate to extracted
  controllers.
- Not part of this integration: JUCE VST3 wrapper, Windows GUI, APC project
  changes, room package-provider validation implementation, private factory
  assets, or force installation.
- Next: APC links this branch/commit and independently compiles the target with
  MSVC x64. CMake and MSVC are unavailable in the Linux research container;
  GCC syntax/link and controller/runtime tests passed here. The proprietary
  Akai SDK build is intentionally not rerun as part of this APC source-sharing
  checkpoint, and approved installed packages were not touched.
