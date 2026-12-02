# Windows VST cross-repository intake — 2026-12-02 Pacific

Source repository 420troll/TROLLfx-Windows-VST, feature/asr10-room-vst3, immutable tip e8555c161f2893da7cd27e4e94a241671923a493 (2026-11-30 04:17 UTC). Engine integration c8d551ba8f36cde937b2d187d76a8448a251c4cb pins shared engine 4e3ea15012efb9972690397232ac53b17bdc76b0. Earlier than consolidated FX Unit. No evidence this repo solves ROM07/37 coefficients: only ROM03/17 portable controllers were supported.

## Essential files at Windows tip
- PROGRESS.md: actual native-first build/install report; pluginval strictness 5 and wet-render smoke checks passed for ROOM and SMALL PLATE, not all 50. ROOM 236 scheduled writes, four fixture hashes validated. Human listening and cross-platform parity open at report date.
- common/asr10/PortableEngineAdapter.cpp: validates exact semantic ID order against JSON definition, explicit unit transforms (percentage/display/hundredths of seconds), cached changed-only parameter submission, invalidates cache on prepare/reset; reports latency and indefinite tail.
- common/asr10/DesktopProcessor.cpp: atomic host plain values, stable IDs, validated identity-keyed state restore, host notification, native generic editor independent of engine, optional WebView2. Missing assets fail silent. No original multi-variation implementation.
- docs/asr10-engine-integration-requirements.md: original clock, asset identity, stereo order, latency, preparation and repeated reset contract.
- docs/asr10-desktop-validation.md and scripts/asr10-audio-parity.py: deterministic dry/wet/automation/impulse/tail stimulus at 44.1/48/96 kHz and 64/256/1024 frames; exact or explicitly tolerated sample comparison, peak/RMS/first divergence. Comparator and stimulus tested, actual reference/candidate renderer adapters incomplete.
- scripts/verify-asr10-vst3-audio.py: actual loaded VST3 dry/wet/tail smoke gate. Adapt to consolidated and standalone ROMs without changing DSP. Wet signal alone does not prove phaser audibility or parameter correctness.
- scripts/generate-asr10-desktop-batch.mjs: definition-driven generation, stable slot identities, current portable coverage 2/50 only.

## Production use
Reuse parity stimulus/comparator, not entire APC framework. First compare actual installed standalone ROM07 and ROM37 against FX Unit V1.0.1 with matching asset identity, factory clock, input routing, raw values, wet/dry policy, latency and initial state. Record exact binary/source hashes. Test host automation with editor closed, then equivalent custom-editor gestures; log semantic ID, native value, ordered committed GPRs and DSP consumers. Use sustained broadband, separate stereo impulses, silent tail and isolated sweeps of phase center/width/rate/feedback/depth and reverb LF/decay. ROM07 test each eligible input port and identify phaser path; ROM37 reproduce ringing with low signal levels and compare raw coefficient boundaries. Do not replace original algorithm or arbitrarily clamp controls. Use lightweight native UI and existing stable IDs; avoid broad framework migration. Preserve approved binaries.

## Scope
Preview editor benchmarks (not production DSP): closed 2.09 MiB, native 76.24 MiB, WebView host 72.61 + children 177.41 MiB; callbacks 0.846/0.831/0.864 microseconds, no over-budget callbacks. No new native builds or renders performed in this intake. No firmware, external assets, binaries or APC framework copied. Source references only.
