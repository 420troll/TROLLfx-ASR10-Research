# All-50 portable controller batch V1

Build from this branch, not from the older two-controller pipeline. The source uses the consolidated 50-slot registry (670 mappings) and existing host-independent FactoryProgramController, plus the three protected ROOM, SMALL PLATE and listening-approved ROM04 portable implementations behind one factory. This is a compile/construction milestone, not an audio or full firmware authenticity claim.

Windows or Linux: configure portable/CMakeLists.txt with BUILD_TESTING=ON; build target TrollfxPortableAll50 in Release; run ctest -C Release --output-on-failure. Use TROLLFX_CORE_HALL_DECAY_COMPAT=ON if needed for collection Hall compatibility. No VST or private assets needed for constructor smoke. Report all errors; do not remove mappings or substitute Mix-only controllers to pass. Report exact counts from tests. Example:
```
cmake -S portable -B build/portable-all50 -DBUILD_TESTING=ON -DTROLLFX_CORE_HALL_DECAY_COMPAT=ON
cmake --build build/portable-all50 --config Release --target TrollfxPortableAll50
ctest --test-dir build/portable-all50 -C Release --output-on-failure
```

After compile, prepare each slot with validated local package, verify real audio and parameter dispatch; use known per-slot standalone routes, no blanket route override. Hall needs the corrected listening-approved compatibility path (not yet wired into factory); generic construction does not authorize generic Hall playback. Specialized ROM03/04/17 definitions differ from consolidated registry; use approved metadata and Mix semantics, not registry defaults. ROM04 uses native internal Mix and no outer wet/dry. No new Windows or Force installs in this initial compile milestone. No rewrite of approved releases. Subsequent common wrapper and generated metadata work must bind every effect to the same factory and preserve source-specific behavior. Report separate counts for compile, package preparation, render, plugin install and listening approval. No claims that 670 mappings are verified firmware behavior.

## Build result — 2026-12-02 01:20 Pacific

Build Codex reports Release aggregate target TrollfxPortableAll50 succeeded at `33403a56e9ab2ba9ed9219b5bdd7c5a6b240d96d`. Three of three CTest tests passed (parameter state, all-50 construction, registry). 50 constructors, 3 preserved specialized paths (ROM03/04/17), 670 registry mappings, 197 variation/default sets. Zero compilation errors; GCC misleading-indentation warning in es5510_small_plate_mappings.hpp. No installation. This establishes shared-runtime compilation and construction only, not all-slot preparation, audio parity, generated wrapper coverage, or listening approval. Hall compatibility and specialized metadata remain explicit integration requirements. Next: common package preparation and standalone wrapper generation, preserve accepted sound and routing; report outcomes separately.

## V2 build result — December 2, 2026, 01:25 Pacific (reported by Build Codex)

Source 28cd8d2bb60c41b39a077a1f9d39f7f4826e814c. Release aggregate TrollfxPortableAll50 built with TROLLFX_CORE_HALL_DECAY_COMPAT=ON. CTest 3/3 PASS: 50 constructors, four specialized paths (Hall, ROOM, Dual Delays, SMALL PLATE), 670 registry mappings, 199/199 ROM40 regeneration checks and 128/128 sine table comparisons. Zero errors or warnings. No plugin installations or modifications to earlier releases. This supersedes V1 compilation status; does not establish all-slot factory-package preparation, audio parity, individual wrapper generation or listening approval. The Hall compatibility source is connected; no fresh Hall audio validation. Hall in-memory prepare remains intentionally unsupported. Next priority: common all-slot package/controller integration and standalone VST3 generation, followed by listening tests, consolidated parity and Force deployment.
