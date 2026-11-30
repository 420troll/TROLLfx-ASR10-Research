# Common Production Engine — Progress Tracker

Last updated: 2026-11-30 01:57 UTC
Current task: publish handoff and metrics checkpoint, then complete distinct ROOM identity and ROM-17 full-range candidate before hardware installation.
Latest completed source commit: `7132ab734bc7a2ed8471773d5cce4f71fd48ea00`.
Developer readiness: M1 COMPLETE for starting isolated Codex 2 integration after this documentation checkpoint is pushed.
Hardware testing readiness: NOT READY; ROOM ID and SMALL PLATE range work need fresh package builds and preflight.
Production readiness: NOT READY; legacy HALL and diagnostic code remains in the common runtime.
Current blockers: Small Plate full-range mapping/build not complete; Force live preflight not yet run.
Next planned task: finish ROM-17 mapped controls and uniquely identified ROOM build, then run package QA and authorized device deployment.
Branch: `feature/common-production-engine-v1`
Published checkpoint: `7132ab734bc7a2ed8471773d5cce4f71fd48ea00`
Working tree: committed checkpoint plus in-progress ROOM ID change and local immutable build artifacts.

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
| 13 | ROOM compatibility build | IN PROGRESS | 90% | Candidate `0.2.0-candidate-5cad7f8132b1-20261130T014636.395739Z` | Build passed, but currently shares approved ROOM ID `TRR2`. In progress: assign `TRR3` and distinct name, rebuild and validate for side-by-side install. |
| 14 | SMALL PLATE full-range parameters | IN PROGRESS | 20% | ROM-17 LCD/transaction captures; limited candidate at `0.1.0-candidate-cd9d038134ab-20261130T014558.044678Z` | Current candidate only exposes adjacent Decay anchors and Mix. Map the captured ROM-17 controls to usable full ranges; some controls lack direct evidence. |
| 15 | GitHub publication | COMPLETE (checkpoint only) | 100% | `origin/feature/common-production-engine-v1` points to `7132ab7` | Publish subsequent reviewed source commits after they pass focused gates. |
| 16 | Codex 2 developer documentation and handoff | IN PROGRESS | 80% | `docs/COMMON_PRODUCTION_ENGINE_V1.md`, schema, provider, adapter; `7132ab7` | Document final stable APIs after ROOM identity and Small Plate updates; update/push handoff commit. |
| 17 | Force installation and hardware testing | PENDING | 0% | No installation attempted in this work | Needs complete unique-ID packages, live device preflight, verified backups and one authorized restart. User authorized install/restart in the current directive. |

## Minimum prerequisites for Codex 2 to begin

Codex 2 can safely begin a local integration now using the shared provider, runtime loading contract, and stereo adapter. Before making the infrastructure its default development base, finish these minimum gates:

1. Publish the current ROOM unique-ID change and document `FactoryIdentity`, validated package, and adapter contracts.
2. Build and validate one clean ROOM package and one separate new-effect package against the published source.
3. Confirm each effect instance owns its DSP and DRAM state and receives its own proven routing, rate, program identity and init schedule.
4. State explicitly that the generic runtime still includes HALL-specific APIs and research trace code until those are split.

Automatic parameter/UI registration and CPU optimization are useful next steps but are **not prerequisites** for Codex 2 to start ROM-05 integration.

## Milestones

- **M1 — Developer Ready: COMPLETE.** Codex 2 can begin isolated integration using the published provider/runtime/adapter contracts and `docs/CODEX2_HANDOFF.md`. HALL-specific and diagnostic cleanup is explicitly not represented as complete.
- **M2 — Hardware Ready: IN PROGRESS (45%).** The ROOM compatibility binary currently reuses `TRR2`; the source change to `TRR3` is uncommitted. SMALL PLATE is still the two-anchor candidate. Both need rebuilds and fresh candidate validation before the already-authorized installation/restart.
- **M3 — Production Ready: IN PROGRESS (35%).** The shared runtime path and RT reset safety work, but HALL/diagnostic isolation, definition-driven parameter/UI generation, broad automated builds and measurements remain.

## Current overall estimate

**Approximately 55% complete** for the requested Common Production Engine V1 scope. The operational shared package/audio path and RT reset fix are in place; the HALL/diagnostic split, definition-driven generation, complete Small Plate mappings, and installation remain.

Estimated remaining effort: roughly **3–6 focused engineering days**, chiefly for Small Plate mapping/integration, runtime separation and device preflight. Physical sound approval remains dependent on user listening.
