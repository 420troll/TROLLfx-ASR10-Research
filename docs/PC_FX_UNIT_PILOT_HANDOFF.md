# TROLLfx ASR10 FX Unit Pilot V0.1

Source pin 5136186c97362dce34810e3d615cb19655c1b889 on chatgpt/asr10-fx-unit. User authorized proceeding with unified FX unit. Research heads at start: 27fe518 local, 4e09191 numerical; no dependency on additional research.

## Implemented source

- Registry references all 50 native definitions (665 mappings). Pilot exposes four algorithms: ROM01 HALL REVERB (7 controls), ROM04 DUAL DELAYS (4), ROM28 GUITAR AMP1 (20, with latest direct-record cutoff refinement), ROM37 PHASER+DDL (10). Total 41 native controls, four independent variation selectors, five global/status parameters; 50 unique IDs verified by source-level checks. Pilot IDs reserve 64 IDs per slot; mapping order is frozen for this pilot.
- Source 865644e: single VST3 wrapper with selection, per-ROM parameter banks, variation recall, state stream, worker thread and generic host controls. No custom editor yet; no claim to expose all 50 algorithms in this first wrapper.
- d8217c5 / 1a5aadf: bounded handoff, 64-frame fade-out/in, per-program output padding to fixed 32-host-sample reported latency, startup dry delay, activation callback. Latency formula uses existing controller's estimate; actual wet alignment and bypass behavior must be checked. Bypass uses mix=0 while processing continues; no separate hard-bypass path.
- eeab675: generator reads validated private provider index, generates only the four selected identities locally. Existing asset checks retained; no proprietary data committed.
- 5136186: opt-in CMake target and two standalone check targets. Steady state one runtime; during switch at most one additional staged/retired runtime. Worker uses 5 ms polling. A new selection during an already queued switch may briefly activate the prior staged program before the latest one; no cancellation yet. Failure retains current active effect, visible status. State restore assumes host serializes restoration with edits; not sample-accurate automation. Global mix defaults 35%, set to 100% manually for guitar/delay testing. ROM04 uses validated single input; other pilot slots legacy equal split pending verified routing. No hidden variation state recovery. Generic editor shows prefixed controls for all four slots.

## Build Codex

Use the existing Windows VST3 SDK/toolchain and authorized local assets. Separate Release build directory; enable ASR10_PC_FX_UNIT_PILOT=ON, set FX_UNIT_FACTORY_ASSET_ROOT and FX_UNIT_RUNTIME_ASSET_ROOT to the existing validated collection. Disable unrelated build targets. Build TrollfxASR10FXUnitPilotV01 and the two optional small checks TrollfxFXUnitRegistryCheck and TrollfxFXUnitSwitchCheck. Run checks and report actual output; if all-50 metadata validation fails, identify slot/field, do not weaken it. Compilation, integrated audio and real assets were not executed by production ChatGPT in this turn. Only static build/source/ID checks passed. Install pilot separately under existing VST3 directory; do not replace individual plugins. Report exact errors, installed path and actual source pin. Do not undertake a lengthy desktop research/validation project; return compile issues promptly for production ChatGPT to fix.

## Listening

Load one FX Unit instance, switch 01/04/28/37 while audio plays. Verify active effect display, failure handling, mix/bypass, independent controls, variations and project save/reopen. Use conservative monitoring; compare to existing individual plugins. Report clicks, delay or missing sound, CPU and memory changes, and actual latency if measured. Next extend selector to all 50 and replace generic host interface with effect-specific editor after switching pilot works. Existing release branches and installed binaries untouched.
