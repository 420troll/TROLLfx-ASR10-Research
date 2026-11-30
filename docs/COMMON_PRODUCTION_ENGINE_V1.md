# Common Production Engine V1 — implementation checkpoint

## Scope and preserved baselines

This work is isolated on `feature/common-production-engine-v1` in `/home/gamer/worktrees/asr10-common-production-engine-v1`. It does not edit the primary checkout, archived candidates or installed Force plugins. The hardware-approved references and immutable binary identities are recorded in [`COMMON_ENGINE_V1_BASELINES.json`](COMMON_ENGINE_V1_BASELINES.json).

Codex 2's ROM-04 V0.7 technical review (`d2a6bdd1db220b0bbf09d3f2818f0b5b121333e9`) was read from `TROLLfx-5510-FX/docs/V0.7_TECHNICAL_REVIEW.md`. Its source `a0466e9699d5bd49c37084df0d8fb1b05d296cc6` is hardware approved. The maintenance cleanup branch `maintenance/dual-delays-v07-source-cleanup` at `7cf9b6e8781a1569b3d264827a35f8a878287199` removes only a redundant include and duplicate message assignment; it does not fix callback reset I/O/allocation, HALL state in the generic runtime or production-linked diagnostics. Codex 2's repository was inspected read-only and remains unchanged.

The product remains individual stereo insert VST2s with unique four-character IDs. There is no combined 50-effect browser or shared mutable DSP instance.

## Common runtime path

1. A small per-effect identity fixes ROM slot/name, variation, program SHA-256, active word count, factory clock and serial/input/output routing.
2. `FactoryPackageProvider` validates the external `provider-index.tsv`, canonical asset paths, package manifest, RUN checkpoint, history and ordered startup schedule. This happens while the provider is constructed on the non-audio path.
3. Each plugin instance owns a `FactoryRuntime`, ES5510 state and 1,048,576-word DRAM image. `loadEffect(ValidatedEffectPackage, FactoryReference)` establishes the original factory program/register state and queues the captured ordered initialization schedule.
4. `process_stereo_insert()` provides the fixed-stack stereo frame adapter, finite input/output handling, current host-to-factory-rate conversion through `FactoryRuntime`, and the existing latency-aligned host wet/dry ring. It keeps the existing linear interpolation and dry-tail behavior.
5. Effect-specific controllers submit ordered GPR groups through the fixed-capacity runtime queue. The portable `EffectController` contract standardizes prepare, stable-ID parameter updates, mix, reset, stereo processing and compact status. ROOM and SMALL PLATE implement this API; their original mapping functions and ordered write scheduling were extracted without reinterpretation. Definition metadata points to the authoritative C++ mapping function; it does not invent or generate coefficient formulas.

The common pieces are now the package verifier, compact callback-safe status/scheduling surface, stereo adapter, ES5510 interpreter/runtime, SDK overlay, skin layout/build helpers and ID registry. ROOM and ROM-02 retain small identity providers; SMALL PLATE uses the same provider directly. Control definitions remain effect-specific.

### Audio-thread safety correction

The Akai SDK calls plugin `reset()` after state load on the audio callback and contains a lazy `prepare()` fallback in `internalProcess()`. The isolated SDK overlay now makes that pre-prepare callback fail closed by clearing provided outputs; it never calls `prepare()` there.

`FactoryRuntime` parses the full checkpoint during non-real-time prepare/load and retains an immutable shared snapshot for validated packages with matching checkpoint identity. Reset restores the already-sized instance DSP/DRAM from that cached snapshot; it does not reopen the checkpoint, lock, or allocate a temporary 2 MiB DRAM vector. Each instance keeps independent live DSP/DRAM; concurrent instances of one validated package share the additional 2 MiB checkpoint image. Legacy un-hashed package loads do not use the shared cache. Reset avoids dynamic status-string formatting on success and failure. A compact `RuntimeRealtimeStatus` is used by plugin callbacks rather than copying the human-readable status strings. Successful `setRegisterGroup()` and every `processStereo()` block no longer assign strings. The focused allocation watcher tests reset, status read, group scheduling and DSP processing; they report zero allocations.

The ES5510 interpreter has `TROLLFX_ENABLE_ES5510_DIAGNOSTICS`, defaulting to `1` for emulator/research builds. Standalone plugin builds set it to `0`: this removes constructor environment-variable parsing, instruction-trace setup, diagnostic run snapshots, the per-instruction register snapshot array and FILE trace writer. The runtime test script builds and runs both settings. Lightweight trace fields/branches remain, so this is not a claim that all diagnostic code/data has been removed. Research CLI builds retain the default behavior.

`TROLLFX_ENABLE_HALL_DECAY_COMPAT` defaults to `1` to preserve the legacy HALL collection and existing research API. Non-HALL standalone plugin builds set it to `0`, compiling out the HALL directional-decay API and original-OS HALL startup resolver while leaving the generic ordered register scheduler intact. The HALL collection build explicitly selects `1`. Some HALL status/event storage is still shared in the public runtime types; full source-level extraction remains a later cleanup.

## Effect-specific initial candidates

### ROOM compatibility candidate

The archived ROOM V0.2 (`TRR2`) and its hardware approval are unchanged. The compatibility build uses distinct ID `TRR3` and product name `TROLLfx ASR10 ROOM Shared V0.2`, so it can coexist with the approved plugin. Immutable package: `force_plugin/dist/candidates/0.2.0-candidate-19d01a164856-20261130T021128.394437Z`. Source commit: `832b9c3ad39356c454895764645edbf86f41a1ca`; ARM32 SHA-256 `505744a29d9a772ef43d1d1f06e8116e2bff693b30dd0cd56cf7cf03d0faf06c`. SDK package/skin checks and native nine-control extrema/Mix audio test pass. Non-Decay ROOM parameter extensions remain provisional, as declared in the manifest.

### SMALL PLATE V0.2

ROM-17 uses the validated 89-word factory microprogram (SHA-256 `784a67346a1c850ee6d5e78d0168a0230149fc19b41dda81ff7ab4b69f3ec72b`) at 29,761.895 Hz, its slot-17 checkpoint and ordered factory init schedule. The original audio path is retained.

The plugin uses unique ID `TRP1`, product name `TROLLfx ASR10 PLATE V0.2`; immutable package `force_plugin/dist/candidates/0.2.0-candidate-b01c7d358741-20261130T021333.135105Z`; source `832b9c3ad39356c454895764645edbf86f41a1ca`; ARM32 SHA-256 `94375aa3eaa8e74108d57667a9a1fd771b7281e9438d1348a977d754f93acab7`.

Its 13 parameters cover decay, predelay, HF damping/bandwidth, two diffusion controls, decay definition, four early-reflection levels, L/R balance and host stereo Mix across two touchscreen tabs. Private OS 3.53 ROM-17 variation-1 reversible anchors include decay 0.71/0.73 seconds on GPR `0x6e`; predelay 0/1 ms on ordered GPRs `0x37/0x22`; HFD 0/1 on `0x6d/0x6c`; bandwidth 99/98 on `0x73/0x74`; diffusion anchors on `0x75/0x76` and `0x77/0x89`; decay-definition 51/52 on `0x71/0x72`; ER level controls on `0xa0`–`0xa3`; and balance near -5/-4 on `0xa5` with an unchanged `0xa4` refresh. Full-range values between and beyond captures are bounded provisional extrapolations, not recovered Ensoniq formulas. Native audio checks observed nonzero output deltas for all 12 DSP parameters, Mix response, wet RMS `0.0899619`, peak `0.259014`; SDK-generated two-tab skin and 0..12 parameter bindings validate. The manifest marks the candidate `playable:false`; the user physically tested it and approved all visible controls for use.

## Build and focused validation

From this worktree, with the pinned SDK at `/mnt/c/Users/Gamer/research/AkaiForceSDK` and available Zig 0.17.1:

```sh
python3 force_plugin/tools/build_room_v02.py --sdk /mnt/c/Users/Gamer/research/AkaiForceSDK --toolchain auto --no-zip
python3 force_plugin/tools/build_small_plate_v01.py --sdk /mnt/c/Users/Gamer/research/AkaiForceSDK --toolchain auto
```

The scripts produce immutable candidates under `force_plugin/dist/candidates`; neither script deploys. The V0.2 SMALL PLATE build checks SDK ARM32/ARM64 package validation, generated skin identity/bindings, per-control native audio differences, wet output and Mix/dry difference. Both experimental manifests use `playable:false`. Their complete `SHA256SUMS` files pass.

### Definition-driven registration and touchscreen generation

`force_plugin/effect-definitions/schema-v1.json` now describes each control's display range/default, registration kind/range, evidence classification and touchscreen page membership. `force_plugin/tools/generate_ui_from_definition.py` validates definition identity against `plugin.json` and the unique ID registry, verifies every control appears on exactly one page, checks defaults/ranges, and emits both the SDK `ui.json` input and a C++ `register_parameters()` header. ROOM (`TRR3`) and SMALL PLATE (`TRP1`) constructors consume the generated registration headers; their builders generate the UI in the staging project and compare the generated header to the checked-in artifact. This removes duplicated parameter declaration code for these two existing builds while preserving the already approved binaries and installed releases.

Reproduce the definition checks without building a plugin:

```sh
python3 force_plugin/tools/generate_ui_from_definition.py \
  --definition force_plugin/effect-definitions/room-v02.json \
  --plugin force_plugin/plugin.json --registry force_plugin/VST_ID_REGISTRY.json \
  --check-ui force_plugin/ui.json \
  --check-header force_plugin/src/room_parameters_generated.hpp
python3 force_plugin/tools/generate_ui_from_definition.py \
  --definition force_plugin/effect-definitions/small-plate-v01.json \
  --plugin force_plugin/small_plate/plugin.json --registry force_plugin/VST_ID_REGISTRY.json \
  --check-ui force_plugin/small_plate/ui.json \
  --check-header force_plugin/src/small_plate_parameters_generated.hpp
```

Effect-specific DSP mapping and asynchronous write scheduling remain hand-written. The next safe generalization is to represent mappings and dependencies in the definition schema; no generic register formula should be inferred from labels.

The batch front end validates all checked-in effect definitions against unique VST metadata and factory-slot identities, then materializes generated inputs plus a machine-readable build plan. Optional catalog inputs make the same command emit a sanitized 50-slot readiness report:

```sh
python3 force_plugin/tools/generate_effect_definition_batch.py \
  --definitions force_plugin/effect-definitions \
  --plugin-root force_plugin \
  --registry force_plugin/VST_ID_REGISTRY.json \
  --catalog docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json \
  --editor-registry docs/ASR10_FACTORY_EDITOR_REGISTRY_V04.json \
  --package-manifest /path/to/local/validated-packages/collection-manifest.json \
  --output /tmp/asr10-effect-build-inputs
```

The repository has two effect-specific parameter definitions (ROOM and SMALL PLATE) plus the generic `FactoryProgramController` fallback. `docs/FACTORY_EFFECT_BATCH_READINESS.json` covers all 50 catalog effects and 594 documented catalog entries; the local validated collection contains packages for all 50. The report lists 22 definition bindings and 19 captured OS/register point mappings. Fourteen slots have some mapping evidence; none is claimed complete under the end-to-end/full-domain criteria, while 36 remain unverified. Captured points are not full-range production-controller evidence. In addition, the generated program-only batch now loaded all 50 local package identities and passed the native DSP audio smoke for each.

`run_factory_batch.py` remains the effect-specific mapping build path for reviewed definitions such as ROOM and SMALL PLATE. The separate [`PROGRAM_ONLY_BATCH_PIPELINE.md`](PROGRAM_ONLY_BATCH_PIPELINE.md) now generates one fallback plugin per factory identity, with original program playback and host Mix, for all slots 1–50. This does not claim those effects have mapped DSP controls. Its generated definitions/providers and native runtime audio are validated; ARM SDK builds still require the pinned Akai SDK and cross toolchain.

```sh
python3 force_plugin/tools/generate_effect_definition_batch.py \
  --definitions force_plugin/effect-definitions \
  --plugin-root force_plugin \
  --registry force_plugin/VST_ID_REGISTRY.json \
  --catalog docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json \
  --editor-registry docs/ASR10_FACTORY_EDITOR_REGISTRY_V04.json \
  --package-manifest /path/to/local/validated-packages/collection-manifest.json \
  --output /tmp/asr10-effect-batch
python3 force_plugin/tools/run_factory_batch.py \
  --build-plan /tmp/asr10-effect-batch/build-plan.json \
  --readiness /tmp/asr10-effect-batch/factory-readiness.json \
  --repo-root . --output /tmp/asr10-effect-batch/execution-plan.json
```

### Initialization schedule count clarification

The earlier `134` ROOM annotation was stale. The local validated capture index records 236 ordered schedule rows for ROM-03 ROOM (slot 3) and 134 for ROM-17 SMALL PLATE (slot 17), each from its own 32,768-frame capture window. ROOM has 236 distinct ordered event IDs ending at relative frame 17,964; SMALL PLATE has 134 ending at frame 406. These are slot-specific captured schedule lengths, not competing counts for one shared initializer. The public ROOM definition now records 236. No factory asset or archived package was modified; private manifest and capture payloads remain local.

All standalone builders now use `build_release.build_sdk_targets()` for the SDK all-target invocation, toolchain selection, production diagnostics define, and HALL compatibility selection. This reduces duplicated command assembly and keeps future builders on the same compile policy. The helper was command-tested for GCC, Zig, and Zig's Python launcher; no effect package was rebuilt for this change.

Focused runtime test:

```sh
bash tools/audio_validation/test_factory_runtime.sh
```

Batch planning regression (temporary output only; no plugin builds):

```sh
python3 tests/test_factory_batch_plan.py
```

This passes. GCC still emits `-Wmismatched-new-delete` in the allocation-watcher test's intentional global `new`/`delete` replacement (malloc/free backing). The test succeeds; this compiler diagnostic has not been hidden or treated as a production allocator finding.

The new `tools/force_simulator/analyze_mapping_families.py` scans the 30 adjacent transition records in `ASR10_FACTORY_DSP_PARAMETER_MAPPINGS_V05.json`, preserving GPR order and signed modulo-24 deltas. The generated [`FACTORY_MAPPING_FAMILY_CANDIDATES_V1.json`](FACTORY_MAPPING_FAMILY_CANDIDATES_V1.json) records four exact destination-plus-delta repeats and six repeated delta-vector candidates. Hall/Room LFD, Detune Rate, Detune Amount and Pre-delay recur exactly at observed adjacent points. These are investigation leads, not proof of shared handlers or full-range formulas.

## Production cleanup status and limitations

ROOM and ROM-02 provider implementation was reduced from two 161-line per-effect files (322 lines) to a shared validator plus two short identity wrappers. The stereo frame loop is one shared allocation-free adapter rather than duplicate backends. The ROOM common-engine build produced 495 KB ARM32 and 583 KB ARM64 binaries; this is a direct build measurement, not a before/after bloat claim because build inputs and SDK overlay changed. The archived ROOM release binaries remain untouched.

The generic source still carries legacy HALL status/event storage, although HALL edit APIs and startup recovery are excluded from non-HALL production builds. Some optional diagnostic state remains in shared ES5510 source. A full source-level HALL extension split and complete removal of diagnostic fields are still needed before calling the production source minimal. Effect-specific mapping targets remain ROOM and SMALL PLATE; the program-only fallback generates all 50 independent targets while leaving all unmapped controls unavailable. Target SDK binaries and hardware listening for this fallback batch are not yet available, so this is not yet a mass-production readiness claim.

ROOM/ROM-02 archived manifests retain their original metadata, including historic `physical_force: NOT_RUN`. This sidecar reconciles approval without rewriting archived packages. ROOM Shared and SMALL PLATE were installed to distinct directories; all installed checksums and ARM32 hashes match. One `acvs.service` restart succeeded. The user physically tested both and reported PASS: they sound great and every parameter is visible and works. Full approval/archive identity is recorded in [`HARDWARE_APPROVED_RELEASES.md`](HARDWARE_APPROVED_RELEASES.md). Experimental package metadata remains unchanged (`playable:false`).

Installed paths:

- `/media/SSD250g/VST2 Plugins/TROLLfx - VST - TROLLfx ASR10 ROOM Shared V0.2` (`TRR3`)
- `/media/SSD250g/VST2 Plugins/TROLLfx - VST - TROLLfx ASR10 PLATE V0.2` (`TRP1`)

If either experimental candidate must be removed, delete only its corresponding directory above and restart `acvs.service`; this does not touch the approved ROOM/HALL/44KHZ/DUAL DELAYS packages.

## Codex 2 handoff

Use `FactoryPackageProvider` with a per-effect immutable identity and `FactoryRuntime` per instance. Include `include/trollfx/stereo_insert_adapter.hpp`, `src/es5510_factory_runtime.cpp`, `src/es5510.cpp`, the capture headers and the existing SDK safety overlay. The effect must supply its factory slot, active program hash/word count, rate, variation, routing, package schedule and its own control mapping. For ROM-05, do not copy ROM-04 register destinations or its port-0 override; validate the ROM-05 route against its checkpoint/program evidence first. Keep ROM-04 V0.7 package/source untouched.
