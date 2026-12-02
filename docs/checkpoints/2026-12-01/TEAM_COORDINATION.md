# AR / TROLLfx ASR-10 — Three-team coordination checkpoint
Updated 2026-12-02 Pacific. This is the current operational handoff; retain README.md and earlier evidence documents as historical/pinned research. Do not treat their older pending statuses as current.

## Shared objective and ownership
Two local Codex sessions and one production ChatGPT conversation. No additional research agent needed. User supplies listening approval.
| Owner | Current responsibility | Publication destination |
| --- | --- | --- |
| Research Codex | Original 68000 CPU background routine recovery, arithmetic, state, cadence, ordered host writes | Original evidence branch or a dedicated research branch; link evidence into canonical checkpoint |
| Diagnostic Codex | Target-effect renderer connections and original/production differential traces | chatgpt/ar-dsp-lab-v01 |
| Production ChatGPT | Numerical analysis, shared calculation families, parameter state, initialization/routing audit, implementation and release source | Separate production development branch; link exact commits into checkpoint |
| User | Ableton/Force listening tests and musical approval | Report effect version, parameter and symptom |
Local compilation/installation is a later bounded task for an available Codex session, not a permanent third agent. No agent should edit another agent's active source branch without coordination.

## Current source and evidence pins (checked against GitHub)
- Canonical checkpoint: ca85a2bb8c7a89874f1e26576e5d321ac49b6ee7 before this coordination update.
- Original modulation evidence: research/evidence/modulation-differential-2026-12-02.json and modulation-differential-2026-12-02-sweeps.jsonl at ca85a2b. 7,289 mixed display/write records, validated local RUN-boundary checkpoints for ROM07/08/37. Sweep pairing is not proof of exact timing or arithmetic.
- Diagnostic toolkit: chatgpt/ar-dsp-lab-v01 at 7e0765f0de9aa1cdfd1c8b588de738f5d5a787ab. Read research/evidence/ar-dsp-lab-v01/README.md and docs/AR_DSP_LAB_V01.md. Self-test, native diagnostics, 41,853 sampled GPR rows per effect, plots, comparator fixtures, original ROM07 WAV and production Hall render reported passed. Target-effect original/production parity remains unverified.
- Production Batch10: chatgpt/pc-experimental10-v1 at ae8e3162712a10437f23ca87aafb2b79f70191e2. Preserve existing installations.
- Original transaction evidence: research/all-rom-firmware-evidence at a5a8de750e629891a751fb0380a5122e5819765d.
- Numerical families: research/chatgpt-numerical-families at 4e091916fc4a3a0de963129bfa1180faf5a01547; research/evidence/CHATGPT_BATCH05_ROTARY_STATE_AUDIT.json.
- Read LATEST_STATUS_2026-12-02.md for user listening results and release decisions; newer evidence above supersedes its older branch tips.

## Research Codex: next executable work
ROM09 first: existing 156 update groups, 17 distinct states, 14/14 static checks and ordered GPR 6C,6A,69,03,96 are already established. Find actual CPU writer and caller from local logs, capture missing instructions and operands, recover cadence, speed/inertia/switch/accumulator and exact coefficient generation. Then ROM07/08 feedback modulation and transition behavior, ROM11/12/13 background routines; expand to ROM35/37 as supported. Existing trace instrumentation is sufficient: proceed with targeted execution, not another planning report. Distinguish initialization, one-time ramps and persistent processing. The reported ROM07 64-step ramp is not yet a verified production law. Publish incremental results, including actual routine address, state, units, arithmetic, clocks, ordered writes and verification count. If a routine is not present, document evidence rather than inventing it.

## Diagnostic Codex: next executable work
The original package metadata is now available in ca85a2b. Local package root reported by research: /home/gamer/research/private-results/asr10-all-50-effects/validated-packages/packages . Verify access and hashes; do not copy proprietary assets to GitHub. ROM07/08/37 each use 89 active words, measured DSP rate 29761.895 Hz, input SER2/output SER1, schedule counts 205/223/125 respectively. Reuse Batch10 runtime/package-loading source rather than constructing a new DSP engine. Build separate diagnostic renderer adapters; align actual RUN state, clocks, input, route and ordered writes. Compare in two modes: identical original write replay to isolate DSP/runtime differences, then production control-stream generation to expose missing CPU behavior. Report first differing frame/instruction/register; verify trace completeness and audio alignment. Use measured oscillator candidates already published. No production arithmetic changes. A metadata path does not prove local asset access.

## Production ChatGPT: next executable work
Consume published numerical sweeps and validate raw state/rounding/coupled controls; ROM08 width saturation at center19 and ROM37 width79 aliases are reported observations, not blanket rules across all states. Preserve exact existing recovered families; do not impose a two-value restriction. Audit initialization writes vs authentic factory state. Design lightweight per-instance frame-clock control scheduling only for recovered CPU routines; do not duplicate DSP-native oscillators. No arbitrary feedback clamps. Keep native external modulation/sidechain out of scope. Production source corrections and AR Batch11 are pending, not completed. Prioritize ROM07/08/35/37; rotary work depends on recovered arithmetic. User preference: factory-only input routing, no diagnostic input slider, *AR display prefix and AR physical filename (Windows restriction), full readable parameter names. Preserve approved releases and hardware-first listening workflow.

## Cross-team handoff protocol
At start/resume, fetch canonical checkpoint and relevant branch tips. Read this file, then the specific evidence and source pin. Recheck upstream tips at task boundaries. Use exact commits and file paths; a branch name alone is not a reproducible evidence pin. If another workstream owns a needed dependency, publish a specific request with input/output contract rather than duplicate the work. Publish incremental findings before moving to the next routine. Every handoff must include:
- Branch and exact commit; what changed.
- Verified observations and test counts; explicitly distinguish provisional inference.
- Remaining blocker or missing input and owner.
- Next executable action, not another general research plan.
- Whether production code, release assets or installed plugins changed.
- Local-only asset identifiers/hashes, never private firmware or raw captures.
No silent merges, destructive cleanup, overwrite of approved releases or broad redesign. Do not call a sampled register match or parser self-test full audio parity. Do not gate all playable releases on exhaustive desktop testing; use focused checks and user listening. GitHub is the shared source of truth, but agents do not automatically see commits or this conversation. User can send the coordination link to each agent once; subsequent handoffs refer to committed evidence. No new code or capture was produced by this coordination update.
