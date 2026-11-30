# Common Production Engine — Progress Tracker

Last updated: 2026-11-30 03:10 UTC
Current task: M3 runtime memory sharing and definition-driven batch compilation; no additional standalone effect development.
Latest completed source commit: `6086970` (HALL decay editor/startup recovery is compile-time excluded from non-HALL plugin builds); immutable checkpoint sharing is under focused regression validation.
Developer readiness: M1 COMPLETE for starting isolated Codex 2 integration after this documentation checkpoint is pushed.
Hardware testing readiness: M2 COMPLETE. ROOM Shared V0.2 (`TRR3`) and SMALL PLATE V0.2 (`TRP1`) both passed user Force hardware testing.
Production readiness: NOT READY; compile-time isolation is partial, while shared HALL status/event storage and diagnostic state remain.
Current blockers: none for the hardware-approved builds. HALL/diagnostics compile switches pass native tests/compilation; no approved package has been rebuilt or modified. The shared immutable checkpoint cache passes the runtime suite after one regression found and corrected in switching from legacy HALL to ROM-02 loading. M3 still needs full HALL source extraction, plan-driven packaging, mapping schema growth, library-scale validation, and Force CPU/RSS measurements.
Next planned task: finish checkpoint-sharing regression review and then remove remaining HALL-only runtime status/event storage from non-HALL builds where safe.
Branch: `feature/common-production-engine-v1`
Published checkpoints: `7132ab734bc7a2ed8471773d5cce4f71fd48ea00`, `705517d`, `832b9c3`, `dd5d68f`, `20f9fed`, `f38d434`, `57b52c9`, `8d99771`, `6086970`.
Working tree: source committed; immutable candidate artifacts are local and untracked under `force_plugin/dist/candidates/`.

Percentages are estimates of each checkpoint's stated scope, not release-readiness scores.

| # | Checkpoint | Status | Complete | Source / evidence | Remaining work or dependency |
|---|---|---:|---|---|---|
| 1 | Shared ES5510 runtime | IN PROGRESS | 84% | `src/es5510_factory_runtime.cpp`, `src/es5510.cpp`; `6086970` | Operational for independent package runtimes. Non-HALL builds compile out HALL editor APIs/startup resolver; shared HALL status/event storage and source-level coupling remain. |
| 2 | Common factory package provider | COMPLETE | 100% | `force_plugin/src/FactoryPackageProvider.{h,cpp}`; `7132ab7` | Codex 2 should consume immutable `FactoryIdentity` and validated package result. |
| 3 | Common stereo audio backend | COMPLETE | 100% | `include/trollfx/stereo_insert_adapter.hpp`; `7132ab7` | Shared fixed-stack adapter is in ROOM/ROM-02/SMALL PLATE builds; retain its current resampler and dry-tail behavior. |
| 4 | Real-time reset safety | COMPLETE | 100% | cached snapshot restore and allocation-watcher test; `7132ab7` | Focused test passes; test allocator emits a known `-Wmismatched-new-delete` warning due to malloc/free override. |
| 5 | Remove legacy HALL-specific runtime code | IN PROGRESS | 25% | `TROLLFX_ENABLE_HALL_DECAY_COMPAT`; `6086970`; native plugin syntax checks | Non-HALL plugin builds compile out HALL edit APIs and original-OS startup resolver; legacy HALL collection retains them. Status/event fields remain shared; full controller extraction is future work. |
| 6 | Separate research/diagnostic infrastructure | IN PROGRESS | 60% | `TROLLFX_ENABLE_ES5510_DIAGNOSTICS`; `f38d434`; both-mode runtime test; object text reduced 8,344 bytes at host `-O2` | Plugin builders compile out environment parsing, ESP instruction-trace setup, run snapshots and per-instruction register snapshot/FILE tracing. Remaining lightweight trace branches and state fields still need separation; no approved package was rebuilt. |
| 7 | CPU optimization | PENDING | 0% | No benchmark collected | Establish a target Force workload and measure before optimizing. Not required for Codex 2's first integration. |
| 8 | Memory optimization | IN PROGRESS | 45% | Validated-package weak checkpoint cache in `src/es5510_factory_runtime.cpp`; runtime tests | Same-package instances share the immutable 2 MiB checkpoint image while keeping separate 2 MiB live DSP DRAM. One instance remains about 4 MiB; no process RSS or Force memory measurement yet. |
| 9 | Effect definition schema | IN PROGRESS | 90% | `force_plugin/effect-definitions/schema-v1.json`; ROOM and SMALL PLATE definitions; `generate_effect_definition_batch.py` | Schema models registration range, evidence and page membership; batch validation rejects duplicate UIDs/slots and emits reproducible build inputs/plan. Add mapping/group/dependency schema and catalog coverage validation. |
| 10 | Automatic parameter registration | IN PROGRESS | 65% | Generated `room_parameters_generated.hpp`, `small_plate_parameters_generated.hpp`; constructors consume these; `20f9fed` | Two existing plugin constructors now register from generated definitions. Generalize parameter metadata and validation to a generator-facing runtime contract, without generating DSP mapping code prematurely. |
| 11 | Automatic touchscreen generation | IN PROGRESS | 75% | `generate_ui_from_definition.py`; both builders generate staged SDK input UI from definitions; `20f9fed` | ROOM and SMALL PLATE definition layouts validate. Add generated layout coverage checks across supported widget/page shapes. |
| 12 | Automated compilation and packaging | IN PROGRESS | 90% | `generate_effect_definition_batch.py`; shared `build_sdk_targets()`; `8d99771` | Batch plan prepares definition inputs; all current builders now share SDK invocation/toolchain/diagnostic/HALL compatibility selection. Package stage/archive logic remains per candidate and the plan does not yet drive a full batch package. |
| 13 | ROOM compatibility build | HARDWARE APPROVED | 100% | Candidate `0.2.0-candidate-19d01a164856-20261130T021128.394437Z`; ARM32 SHA `505744a29d9a772ef43d1d1f06e8116e2bff693b30dd0cd56cf7cf03d0faf06c`; UID `TRR3`; tag `asr10-room-shared-v0.2-hardware-approved` | User reports sound PASS and all parameters visible/working; package archive/hash recorded in `docs/HARDWARE_APPROVED_RELEASES.md`. |
| 14 | SMALL PLATE full-range parameters | HARDWARE APPROVED (provisional fidelity) | 100% | Candidate `0.2.0-candidate-b01c7d358741-20261130T021333.135105Z`; ARM32 SHA `94375aa3eaa8e74108d57667a9a1fd771b7281e9438d1348a977d754f93acab7`; UID `TRP1`; tag `asr10-small-plate-v0.2-hardware-approved` | User reports sound PASS and all parameters visible/working. Extrapolations remain provisional versus OS fidelity; archive hashes are in the approval document. |
| 15 | GitHub publication | COMPLETE | 100% | `origin/feature/common-production-engine-v1` points to `20f9fed`; approval tags and GitHub release archives published | Publish each next cohesive infrastructure checkpoint; package artifacts remain outside Git and are preserved in Releases/local archive. |
| 16 | Codex 2 developer documentation and handoff | IN PROGRESS | 80% | `docs/COMMON_PRODUCTION_ENGINE_V1.md`, schema, provider, adapter; `7132ab7` | Document final stable APIs after ROOM identity and Small Plate updates; update/push handoff commit. |
| 17 | Force installation and hardware testing | COMPLETE | 100% | User hardware PASS for installed ROOM `TRR3` and PLATE `TRP1`; exact binaries archived and tagged | None for these builds. No existing approved plugin directory was replaced. |

## Minimum prerequisites for Codex 2 to begin

Codex 2 can safely begin a local integration now using the shared provider, runtime loading contract, and stereo adapter. Before making the infrastructure its default development base, finish these minimum gates:

1. Publish the current ROOM unique-ID change and document `FactoryIdentity`, validated package, and adapter contracts.
2. Build and validate one clean ROOM package and one separate new-effect package against the published source.
3. Confirm each effect instance owns its DSP and DRAM state and receives its own proven routing, rate, program identity and init schedule.
4. State explicitly that the generic runtime still includes HALL-specific APIs and research trace code until those are split.

Automatic parameter/UI registration and CPU optimization are useful next steps but are **not prerequisites** for Codex 2 to start ROM-05 integration.

## Milestones

- **M1 — Developer Ready: COMPLETE.** Codex 2 can begin isolated integration using the published provider/runtime/adapter contracts and `docs/CODEX2_HANDOFF.md`. HALL-specific and diagnostic cleanup is explicitly not represented as complete.
- **M2 — Hardware Ready: COMPLETE.** User tested ROOM Shared V0.2 (`TRR3`) and SMALL PLATE V0.2 (`TRP1`) on the Force and approved both; exact binaries, package archives, hashes and source tags are recorded.
- **M3 — Production Ready: IN PROGRESS (60%).** The shared runtime path and RT reset safety work. ROOM/SMALL PLATE definitions drive registration and touchscreen generation; batch validation emits a build plan; builders share SDK invocation and compile-time diagnostics/HALL selection. Validated plugin instances can share immutable reset snapshots while maintaining private DSP state. Native runtime and plugin syntax checks pass. Full HALL source extraction, plan-driven package orchestration, broader definitions and target CPU/RSS measurement remain.

## Current overall estimate

**Approximately 78% complete** for the requested Common Production Engine V1 scope. M1 and M2 are complete. Definition-driven registration/UI, batch planning, common SDK invocation, and compile-time isolation of HALL editor/research trace paths are in place for non-HALL builds. Validated instances now share immutable package snapshots. M3 still needs source-level runtime separation, plan-driven packaging, scalable mapping definitions, and target CPU/memory evidence.

Estimated remaining effort: roughly **3–6 focused engineering days**, chiefly for runtime separation, definition-driven generation, batch build/package tooling and production measurements.
