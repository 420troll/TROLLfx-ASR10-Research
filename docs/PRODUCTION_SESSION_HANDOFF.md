# Production ChatGPT session handoff — 2026-12-01

Start by reading docs/TROLLFX_DEVELOPMENT_WORKFLOW.md on this branch (checkpoint 8d9d43e). That is the canonical user-directed workflow. One ChatGPT role (may span chats), one consolidated local research Codex, one compile/install Codex, user listening tests. Do accessible analysis and source development directly on GitHub. Do not delegate research or coding that ChatGPT can perform. Research and production proceed independently.

## Resume here: PC Batch 02

Develop ROM14 SMALL ROOM, ROM15 LARGE ROOM, ROM16 HALL REVERB2, ROM18 LARGE PLATE, ROM19 REVRSE REVRB as five separate VST3 listening candidates with one shared frontend and aggregate build target. Batch 02 has NOT been implemented or compiled yet. Use production base chatgpt/rom25-pc-v03 at 8652c892510fe5cac6f2867298eb61ba78bc65c7; inspect latest related branches before branching. Preserve existing identities/binaries. Read include/trollfx/pc_batch01_handlers.hpp, plugin/source/pc_batch01_effect.cpp, tools/generate_pc_batch01_identity.py, plugin/CMakeLists.txt, controller and adapter. Prefer the existing shared runtime. Do not copy five wrappers. Use separate new branch/commit, per-slot identities, short names, host parameter notifications for presets, full usable bounded ranges with provisional mappings labeled. User will listen; skip optional validators/regression/offline audio gates. Required compile/link/package/install still necessary. Do not claim compiled here.

## Recent user acceptance

ROM25 V0.3 passed Ableton listening: all exposed controls, presets and panning work. Preserve it. Shared stereo input split across three configured input ports at 33% amplitude each, no raw serial selector. Original bus mix controls retained. Reuse principle for multi-bus inserts (PC and Force), but verify per-effect ports, headroom, and dry paths; keyed dynamics may need a separate detector input. This does not prove original bus topology or missing tap mappings, or Force approval. ROM06/33/34/36 batch generally worked. ROM42 V0.1 all exposed parameters/presets passed. ROM07 V0.1 and ROM35 V0.3 listening-approved. Other statuses in workflow. Do not reopen accepted releases solely for numerical refinements.

## Evidence for next batch

- Consolidated branch research/all-rom-firmware-evidence; read research/evidence/rom{14,15,16,18,19}/control-transactions.json, variations.json, parameter-inventory.json and available coefficient-calculations.json, routing.json; inspect actual register roles and documented ranges.
- Independent timing audit research/evidence/CHATGPT_REVERB_BATCH02_OFFSET_AUDIT.json at b068a232e4b301cb8a4a6c2d99f1da71a28d8c04. 56 observed writes across 20 consistent control/destination groups (includes duplicate captures). Formula ((30*display_ms+offset_words)<<8) modulo 24 bits; observed anchors only; memory limits and actual full ranges unresolved.
- ROM19 reverse envelope observations 100ms=2892,125ms=2314,500ms=578,533ms=542. Approx reciprocal coefficient, different from compressor near-unity timing; actual time table and scaling unresolved.
- Other ChatGPT's treble audit at a891d05ea17bb40d906a7bb4958f8d3ea31415b1 on chatgpt/all50-calculation-family-audit, research/evidence/CHATGPT_TREBLE_FREQUENCY_FAMILY_AUDIT.json: nine ROMs, eight distinct measured frequencies, signed complementary coefficients, <=1 LSB candidate error. Use in future EQ work, preserve observed anchors, 14/15k endpoints need attention, do not extrapolate beyond Nyquist blindly.
- Research team requested to recover reverb decay raw/display tables, LF coupling, detune lookup, reflection sends/balance, reverse envelope and memory limits using existing captures first. Do not repeat existing analysis, do not wait for complete evidence. Check new research branch commits and audit branch findings before implementation. Missing destinations should be omitted or provisional reuse explicitly justified; never invent register assignments.

## Finish this handoff

Develop and publish Batch 02 source directly. Give build Codex one exact pinned commit, CMake flag and aggregate target, validated existing asset configuration; user tests. Continue to document concrete listening outcomes and workflow decisions. Preserve all earlier approved Windows and Force effects. No background progress from this chat unless an actual automation is configured; existing research monitor is separate.
