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

Select individual or multiple slots with `--slots 3` or `--slots 1,4-8`.
Each selected slot reports start/end and elapsed time. The report is atomically
checkpointed after each slot; resume an interrupted run with the same output
path and `--resume`. Resume verifies the candidate manifest, SDK commit,
generated-source fingerprint, ARM32 hash and complete `SHA256SUMS` inventory.
Failed or stale selected slots are retried; verified candidates are skipped.
Compilation, packaging and installation remain separate operations.

The generated wrapper implements the SDK lifecycle `reset()` by restoring the
already prepared factory checkpoint through `FactoryProgramController::reset`.
The pinned SDK documents reset calls on resume and after state load. The
controller reset uses the cached checkpoint and fixed-size DSP state; it does
not reopen package files or allocate. This correction changes generated plugin
sources, so candidates built before it are retained as historical artifacts and
must be rebuilt before they can be called current-source candidates.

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

## Recorded all-50 SDK batch (2026-11-30)

The generated batch had 50 unique targets and the pinned SDK build report
records **50 built, 0 failed** in 1166.52 seconds using SDK commit
`4521c247a2deae30efb9e93d53fc8f9390c51e81`. All 50 candidate package checksum
inventories were independently recomputed from disk and matched their
`SHA256SUMS`, release manifest ARM32 hashes and build-report ARM32 hashes.
Native package/controller runtime smokes passed for all 50 earlier in the same
batch effort: finite non-silent wet output with a measurable wet-versus-dry
difference. That native smoke exercises the shared controller and original
factory package; it is not a test of each packaged ARM binary. Candidate-bound
binary audio and physical Force tests were not run.

The generated names are limited to 31 ASCII bytes, fit the SDK VST name field,
and match package metadata. Regenerating the input set twice from the same
provider index and registry produced byte-identical output across 252 files.
The catalog includes two factory rates (29,761.895 and 44,100 Hz); generation
uses the validated package index rather than ROM-name assumptions.

The sanitized build summary is in
[`FACTORY_PROGRAM_BATCH_BUILD_20261130.md`](FACTORY_PROGRAM_BATCH_BUILD_20261130.md).
Private package payloads, factory identity hashes and generated candidate
directories remain local and untracked.

All 50 generated wrapper translation units also passed a strict Linux C++17
syntax check (`-Wall -Wextra -Wpedantic -Werror`) against a minimal local shim
for the SDK plugin API. This checks generated syntax only; it does not replace
compilation against the actual Akai SDK. On the deterministic test signal,
slots 28 and 30 reached near-full-scale output (expected possible amp/distortion
behavior, not yet physically level-reviewed); the batch smoke does not apply
attenuation or claim calibrated output levels.

That successful 50-target build predates the wrapper reset-lifecycle correction
above. The scripts now support selective builds, live per-slot progress and
validated resume, but the corrected wrapper has not yet been rebuilt against the
SDK. Preserve the earlier candidates unchanged; rebuild selected/all targets
from the current generator when producing a current-source experimental set.
