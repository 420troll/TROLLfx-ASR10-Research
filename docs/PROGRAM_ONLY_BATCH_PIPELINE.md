# Program-only factory batch generation

This is the automatic fallback path for factory slots without a reviewed DSP
parameter controller. It builds one independent experimental stereo insert per
factory slot using its validated original program/checkpoint and the shared
`FactoryProgramController`. Its only exposed parameter is host wet/dry Mix.
No undocumented DSP parameter is presented as editable.

## Inputs and privacy

The input is the local `provider-index.tsv` emitted by
`force_plugin/tools/prepare_force_assets.py` after the trusted importer accepts
the 50-package collection. It points only to validated package manifests,
RUN checkpoints, firmware event history and ordered initialization schedules.
The generator cross-checks each row against its package manifest, verifies the
manifest/checkpoint/history/schedule digests, validates reset and program-commit
evidence, requires a supported stereo route, and rejects anything other than
exactly slots 1 through 50.

Generated `definition.json`, identity C++, and the batch plan contain factory
program hashes. Keep the generated tree and package candidates in local build
storage; do not add them to Git. No factory payloads are copied into plugin
packages. The plugin reads the separately installed factory asset tree.

## Generate the 50 targets

```sh
python3 force_plugin/tools/generate_factory_program_batch.py \
  --provider-index /home/gamer/asr10-force-assets-v1/provider-index.tsv \
  --output /tmp/trollfx-program-only-batch
```

This emits 50 per-slot definitions, `plugin.json`, `ui.json`, generic plugin
wrappers and immutable factory-provider identities. Stable VST IDs `F001` to
`F050` are reserved in `force_plugin/VST_ID_REGISTRY.json`. Each target has one
Mix control (0–100%, 35% default), one EFFECT page and zero exposed factory DSP
controls. The sample rate, program size, name and routing come from each
validated package, not from a ROM-name heuristic.

## Plan or build/package

Dry-run validates the generated plan and the current asset-index hash without
requiring the SDK:

```sh
python3 force_plugin/tools/build_factory_program_batch.py \
  --generated-root /tmp/trollfx-program-only-batch \
  --asset-root /home/gamer/asr10-force-assets-v1 \
  --output /tmp/trollfx-program-only-build-plan.json
```

Execution uses the pinned Akai SDK overlay and an ARM32/ARM64 toolchain. It
produces separate immutable, `playable:false` candidates under
`force_plugin/dist/candidates/`. It never installs them:

```sh
python3 force_plugin/tools/build_factory_program_batch.py \
  --generated-root /tmp/trollfx-program-only-batch \
  --asset-root /home/gamer/asr10-force-assets-v1 \
  --sdk /path/to/AkaiForceSDK --toolchain auto \
  --output /tmp/trollfx-program-only-build-report.json --execute
```

Each build verifies SDK package validation, TUI/Q-Link output, ARMv7 hard-float
and AArch64 ABI, and package checksums. Errors are reported per effect, and
already created immutable candidates are not overwritten. Compilation,
packaging and installation are separate operations.

## Native all-slot DSP smoke

With a generated identity header and local validated assets:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic \
  -Iinclude -Isrc -Iforce_plugin/src -I/tmp/trollfx-program-only-batch \
  tests/factory_program_batch_audio.cpp \
  force_plugin/src/FactoryPackageProvider.cpp src/es5510.cpp \
  src/es5510_factory_runtime.cpp src/factory_program_controller.cpp \
  -ldl -pthread -o /tmp/trollfx-factory-program-batch-audio
TROLLFX_FACTORY_PACKAGES_DIR=/home/gamer/asr10-force-assets-v1 \
  /tmp/trollfx-factory-program-batch-audio
```

The smoke runs the original program at full wet Mix with deterministic stereo
input and compares it against a separate dry run. It rejects package load or
prepare failures, silence, non-finite output, excessive peaks and a missing
wet/dry difference. It is a functional native-runtime check, not a claim of
original-hardware fidelity or parameter completeness.

## Current execution result

The generated batch has 50 unique targets. All 50 package/controller runtime
smokes passed on Linux native: finite non-silent wet audio with a measurable
wet-versus-dry difference. The imported package identities use two factory
rates (29,761.895 and 44,100 Hz) and one validated stereo route; slot 2 is
44KHZ REVERB and slot 3 is ROOM REVERB according to the package manifests.
That is why generation follows the verified provider index rather than the
simplified collection summary.

All 50 generated wrapper translation units also passed a strict Linux C++17
syntax check (`-Wall -Wextra -Wpedantic -Werror`) against a minimal local shim
for the SDK plugin API. This checks generated syntax only; it does not replace
compilation against the actual Akai SDK. On the deterministic test signal,
slots 28 and 30 reached near-full-scale output (expected possible amp/distortion
behavior, not yet physically level-reviewed); the batch smoke does not apply
attenuation or claim calibrated output levels.

The Akai SDK and Zig/complete GNU cross-toolchain are not installed in the
current environment. Therefore ARM32/ARM64 plugin compilation and immutable
candidate packaging remain pending. The executor was dry-run validated, and
`--execute` reports the missing SDK instead of generating incomplete packages.
