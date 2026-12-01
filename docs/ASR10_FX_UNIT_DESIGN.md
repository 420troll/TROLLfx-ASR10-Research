# TROLLfx ASR-10 FX Unit — design and refinement plan

## Status and user direction
User reports that some Batch 05/06 plugins were tested and seemed okay (2026-12-01). This is broad positive listening feedback, not individual approval of every algorithm or control. All 50 slots have source candidates; all 20 Batch05/06 binaries independently load per scan diagnostics c2c3d0e. Preserve existing releases. Work on a new collection rather than overwriting them. Source base 913848f includes four unpublished V0.2 revision candidates. Research readiness d4e6ba7/4e09191; local evidence 496c0dc. Machine-readable inventory: ASR10_FX_UNIT_CATALOG.json (6bda741). 50 slots, 661 reported source mappings including provisional R2 Time in ROM23; counts not proof of complete native control coverage.

## Product
One stereo insert, one original ES5510 processing program active at a time. Effect selector 01–50, original names, independent Variation selector (four original LCD names where captured, ROM02 only captured default until recovered), Mix, Bypass, input/output gain only if needed, and selected effect's native controls. Distinguish 50 algorithms from their variations. Simple paginated editor; no dummy meters, raw serial-port selectors, or required Q-Link assignments. Keep all native parameter labels, units and legal ranges in definitions. Windows VST3 first for Ableton listening, then Force ARM VST2 wrapper; one framework-neutral engine. Do not resurrect the historical Force collection's cluttered 64-parameter editor (deployment d1235e4 recorded usability failure).

## Source audit — do not destabilize the working DSP
- Retain original microprograms, shared arithmetic tables, immutable validated local assets and existing mapping encoders.
- src/factory_program_controller.cpp service_parameter_writes currently handles one pending group per callback and uses the applied peer value. Preset and coupled edits can traverse intermediate states and depend on host block size. Design bounded DSP-frame scheduling, coherent coupled/group updates and completion status; compare 64/256/1024-frame behavior before merging. Preserve exact order of known original write groups.
- plugin/source/pc_batch01_effect.cpp recallVariation publishes normalized UI values but applies only mapped values, with no proof of hidden-state restoration. Separate actual variation state availability from displayed preset labels. Never claim ROM31 cabinet variation works merely because gain changes.
- Frontend applyAll uses integer equal-amplitude split across serial input ports for split-input builds. Do not make this universal. Use verified per-ROM input/output route and explicit conservative fallback until evidence arrives. External sidechain is not assumed supported.
- Frontend bypass copies input immediately while controller dry path is delayed. For collection align dry/bypass/wet latency; fade switching transitions. Fixed reported maximum latency or explicit host restart on latency changes; choose and test before release.
- Frontend initialize prepares assets/runtime at 48k, then setupProcessing prepares again. Avoid preparing/hash-reading all fifty effects at scan, and avoid redundant work where possible. Keep fail-closed validation; file I/O, heavy preparation, hashing and destruction outside audio callback.
- Parameter bounds, state restore, nonfinite input and encoder failure should be explicit and deterministic. No silent promise of applied controls merely from target acceptance.
- Existing provisional families and unresolved filters must stay labeled. Do not redesign core solely because full firmware equivalence is not yet established.

## Architecture
Catalog of 50 immutable definitions resolves source mapping, factory identity (actual validated metadata, not guessed catalog clock), routing, variation availability and default values. Reuse source mapping headers via adapters; include standalone ROM07/08/10/35/42 only after exact source adapters identified. Generate host/editor metadata from same source definitions to prevent drift. Validate unique slot/control IDs, legal defaults, actual program identity, variation references and bounded write groups.

One active FactoryProgramController/ES5510 instance. Prepare selected program off audio thread with existing validated provider/checkpoint; optionally one bounded staging instance while switching, never fifty preloaded processing engines. On failure keep previous program active and report status. Use generation-tagged requests and audio-safe handoff at block/frame boundaries; discard obsolete results. Switch using a short bounded fade and retire old runtime off audio thread; clear old algorithm memory by loading selected checkpoint. Measure memory/CPU and switching on Force before deployment. One active processing path in steady state; no file I/O, unbounded allocation or mutex wait on process path.

VST3: stable algorithm selector, variation selector, mix/bypass and stable per-ROM automation IDs, not reinterpreting the same generic knob IDs across algorithms. Custom editor shows only current effect. Preserve host project state with versioned schema containing slot, variation, normalized/native parameter IDs and values; do not rely on array order. State restoration must not trigger unintended preset resets. Reject corrupt/unknown state safely. Force: separate UI adapter and fixed supported parameter ABI, dynamic effect-specific pages if supported; defer Q-Links. Keep the standalone builds as an A/B reference.

## Refinement sequence
1. High-impact musical completeness: guitar LP ROM28–30, rotary speed ROM09, VCF/wah ROM12/13/27, cabinet variations ROM31, missing dynamics filters and routing ROM43–48/50. Research in parallel; integrate only bounded evidence. Pitch pan/ROM23 V0.2 already staged; compile and listen separately.
2. Create collection catalog/adapter and first switching pilot with Hall, Dual Delays, a guitar amp and a modulation effect. Verify all 50 compile definitions before extending build target. One original runtime, not fifty linked plugin wrappers. Do not claim the pilot is complete until actual compile/load.
3. Complete all 50 selectable programs and variation availability; verify same settings/input produce same output as standalone reference within expected transition and latency differences.
4. User tests collection on Ableton; then build Force edition, measure actual switching/CPU/memory, verify clean touchscreen, preserve earlier approved binaries.

## Listening priorities
- ROM04/05: 100% wet, independent L/R, feedback and dry/wet response; original rate/DRAM boundary still unresolved.
- ROM09: rotor speed control absent; don't call static rotor state authentic switching.
- ROM28–30/43–48/50: missing cutoff controls and detector semantics.
- ROM31: listen for actual cabinet change between variations, not just gain.
- ROM38–41: modulation, pitch, stereo pan/spread and variation changes.
Use user reports to narrow refinement; no need to retest every parameter before building initial collection. Document source/compiled/installed/listening status separately.

## Current checkpoint
Design and catalog published only. No unified runtime or compiled collection yet. No changes to existing V0.1/V0.2 effect code or installed plugins in this design pass. Next implement actual registry adapters and minimal four-algorithm switching pilot with separate build target. No autonomous background work implied.
