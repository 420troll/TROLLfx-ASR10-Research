# Common Production Engine — Progress Tracker

Last updated: 2026-11-30 02:16 UTC
Current task: install the distinct ROOM compatibility and provisional full-range SMALL PLATE experimental candidates for hardware listening.
Latest completed source commit: `832b9c3ad39356c454895764645edbf86f41a1ca` (published).
Developer readiness: M1 COMPLETE for starting isolated Codex 2 integration after this documentation checkpoint is pushed.
Hardware testing readiness: PACKAGE READY; fresh candidates passed package and focused native audio checks; installation is authorized and in progress.
Production readiness: NOT READY; legacy HALL and diagnostic code remains in the common runtime.
Current blockers: none before install; physical audition remains pending. Small Plate extrapolations are provisional and explicitly not original-fidelity claims.
Next planned task: copy both verified packages to distinct native SDK plugin directories, verify installed hashes/resources, restart `acvs.service` once, and confirm host recovery.
Branch: `feature/common-production-engine-v1`
Published checkpoints: `7132ab734bc7a2ed8471773d5cce4f71fd48ea00`, `705517d`, `832b9c3`.
Working tree: source committed; immutable candidate artifacts are local and untracked under `force_plugin/dist/candidates/`.

Percentages are estimates of each checkpoint's stated scope, not release-readiness scores.

| # | Checkpoint | Status | Complete | Source / evidence | Remaining work or dependency |
|---|---|---:|---|---|---|
| 1 | Shared ES5510 runtime | IN PROGRESS | 80% | `src/es5510_factory_runtime.cpp`, `src/es5510.cpp`; `7132ab7` | Operational for independent package runtimes; split remaining HALL-specific paths before calling it a clean common core. |
| 2 | Common factory package provider | COMPLETE | 100% | `force_plugin/src/FactoryPackageProvider.{h,cpp}`; `7132ab7` | Codex 2 should consume immutable `FactoryIdentity` and validated package result. |
| 3 | Common stereo audio backend | COMPLETE | 100% | `include/trollfx/stereo_insert_adapter.hpp`; `7132ab7` | Shared fixed-stack adapter is in ROOM/ROM-02/SMALL PLATE builds; retain its current resampler and dry-tail behavior. |
| 4 | Real-time reset safety | COMPLETE | 100% | cached snapshot restore and allocation-watcher test; `7132ab7` | Focused test passes; test allocator emits a known `-Wmismatched-new-delete` warning due to malloc/free override. |
| 5 | Remove legacy HALL-specific runtime code | PENDING | 10% | `src/es5510_factory_runtime.cpp` | HALL editor state, HALL decay functions and legacy effect APIs remain. Requires isolated extension/core split and regression tests. |
| 6 | Separate research/diagnostic infrastructure | IN PROGRESS | 25% | documented in `docs/COMMON_PRODUCTION_ENGINE_V1.md`; `7132ab7` | Optional trace branches are still compiled in shared ES5510 source; remove behind build selection without losing research builds. |
| 7 | CPU optimization | PENDING | 0% | No benchmark collected | Establish a target Force workload and measure before optimizing. Not required for Codex 2's first integration. |
| 8 | Memory optimization | IN PROGRESS | 30% | Runtime snapshot and DRAM notes in architecture doc; `7132ab7` | Per-instance live DRAM is 4 MiB, checkpoint snapshot also contains a 4 MiB DRAM image; quantify full peak RSS and consider storage sharing only if safe. |
| 9 | Effect definition schema | IN PROGRESS | 70% | `force_plugin/effect-definitions/schema-v1.json`, ROOM/SMALL PLATE examples; `7132ab7` | Descriptive schema exists; validation and consumption by generation tools are incomplete. |
| 10 | Automatic parameter registration | PENDING | 15% | Per-effect plugin constructors remain authoritative | Build shared typed registration/metadata helper, preserving effect-specific mappings and stable IDs. |
| 11 | Automatic touchscreen generation | IN PROGRESS | 35% | Existing SDK `gen_ui.py`, Small Plate/ROOM skin generation; `7132ab7` | Generation works per plugin, but layout is not yet emitted from effect definitions. |
| 12 | Automated compilation and packaging | IN PROGRESS | 80% | ROOM and SMALL PLATE candidate builders; `7132ab7` | Builders create immutable candidates and validate hashes/ABI; unify builders only after the interface stabilizes. |
| 13 | ROOM compatibility build | COMPLETE | 100% | Candidate `0.2.0-candidate-19d01a164856-20261130T021128.394437Z`; ARM32 SHA `505744a29d9a772ef43d1d1f06e8116e2bff693b30dd0cd56cf7cf03d0faf06c`; UID `TRR3` | Package checksums, SDK package/skin validation and native nine-control audio tests pass. Physical audition pending installation. |
| 14 | SMALL PLATE full-range parameters | COMPLETE (experimental mapping) | 100% | Candidate `0.2.0-candidate-b01c7d358741-20261130T021333.135105Z`; ARM32 SHA `94375aa3eaa8e74108d57667a9a1fd771b7281e9438d1348a977d754f93acab7`; UID `TRP1` | 13 controls across two tabs, captured anchors plus bounded provisional extrapolation. Focused native audio tests show measurable deltas and safe output. Physical audition pending installation; non-anchor behavior is not claimed original-firmware accurate. |
| 15 | GitHub publication | COMPLETE | 100% | `origin/feature/common-production-engine-v1` points to `832b9c3` | Candidate provenance and hardware results will be added in the next docs checkpoint. |
| 16 | Codex 2 developer documentation and handoff | IN PROGRESS | 80% | `docs/COMMON_PRODUCTION_ENGINE_V1.md`, schema, provider, adapter; `7132ab7` | Document final stable APIs after ROOM identity and Small Plate updates; update/push handoff commit. |
| 17 | Force installation and hardware testing | IN PROGRESS | 75% | Live preflight: ARMv7, `acvs.service` active, 174.4 GiB free, both unique targets absent; preflight read-only | Install two distinct package directories, verify files, perform one authorized restart, confirm service/device recovery. User authorized install/restart for this task. |

## Minimum prerequisites for Codex 2 to begin

Codex 2 can safely begin a local integration now using the shared provider, runtime loading contract, and stereo adapter. Before making the infrastructure its default development base, finish these minimum gates:

1. Publish the current ROOM unique-ID change and document `FactoryIdentity`, validated package, and adapter contracts.
2. Build and validate one clean ROOM package and one separate new-effect package against the published source.
3. Confirm each effect instance owns its DSP and DRAM state and receives its own proven routing, rate, program identity and init schedule.
4. State explicitly that the generic runtime still includes HALL-specific APIs and research trace code until those are split.

Automatic parameter/UI registration and CPU optimization are useful next steps but are **not prerequisites** for Codex 2 to start ROM-05 integration.

## Milestones

- **M1 — Developer Ready: COMPLETE.** Codex 2 can begin isolated integration using the published provider/runtime/adapter contracts and `docs/CODEX2_HANDOFF.md`. HALL-specific and diagnostic cleanup is explicitly not represented as complete.
- **M2 — Hardware Ready: IN PROGRESS (85%).** Unique ROOM (`TRR3`) and SMALL PLATE (`TRP1`) packages are immutable, hash-verified, SDK validated and pass focused native audio tests. Install/restart and plugin discovery are the remaining gates; user listening is next.
- **M3 — Production Ready: IN PROGRESS (35%).** The shared runtime path and RT reset safety work, but HALL/diagnostic isolation, definition-driven parameter/UI generation, broad automated builds and measurements remain.

## Current overall estimate

**Approximately 65% complete** for the requested Common Production Engine V1 scope. The published shared package/audio path and RT reset fix are in place; distinct ROOM and full-range experimental SMALL PLATE candidates are built. HALL/diagnostic separation, definition-driven parameter/UI generation, CPU measurements and hardware listening remain.

Estimated remaining effort: roughly **3–6 focused engineering days**, chiefly for runtime separation, definition-driven generation and production measurements. Physical sound approval remains dependent on user listening.
