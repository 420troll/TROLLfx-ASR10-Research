# Standalone ASR-10 effects: production handoff

Scope: individual factory effects, Windows VST3 first, Akai Force VST2 second.
This is the canonical workflow for new standalone effects. It does not replace
historical firmware evidence or instructions for the legacy collection.
Read the applicable effect's evidence before editing source.

## 1. Select the right baseline

- Confirm repository, branch, worktree, clean/dirty status and actual HEAD.
- Preserve the user's working binaries, commits, asset identities and local
  changes. Never reset/clean a dirty worktree or overwrite an accepted bundle.
- ROM-10 V0.4 source baseline: branch chatgpt/rom10-v04, commit f9f4078
  (user listening-approved on Windows; installed binary hash not independently
  retrieved here). ROM-10 V0.5 variation candidate: chatgpt/rom10-v05,
  implementation commit 388f68b; local build/listening approval must be recorded
  separately. Do not call it Force-approved.
- Other previously approved effects remain protected in their own releases.
  Do not migrate them until the replacement is tested and separately approved.

## 2. Source precedence and duplicate prevention

One effect definition per slot per production revision; stable parameter IDs
must not be duplicated. One shared DSP runtime and controller, not one copy per
algorithm. One evidence directory per slot: research/evidence/romNN/.
Use existing files rather than generating new versioned reports for every edit.

Resolve conflicting records by scope and provenance, not by the newest filename:
1. Actual live OS editor observations and original transaction/operand evidence
   establish original behavior.
2. Accepted source and binary establish the tested production implementation,
   which may be provisional relative to the original firmware.
3. Curated per-slot evidence documents the above, with source references.
4. Manual-derived catalog and older summary reports are discovery aids, not
   executable mappings or authoritative defaults when live evidence disagrees.

Do not silently merge values from different slots, variations or firmware
versions. Correct inaccurate summaries in place, with provenance. Historical
reports remain historical. The original catalog is not a production registry.

## 3. Codex local evidence request (copy for each selected ROM)

Codex owns local emulator, firmware, validated package and capture access.
ChatGPT can inspect and edit the GitHub repository, not the user's local disk.

For ROM-NN, inspect existing local material first. Relevant starting points:
- /home/gamer/research/private-results/
- asr10-resumable-discovery-20261127/batch-a-v1/slot-NN/
- asr10-time-mod-control/
- asr10-all-50-effects/validated-packages/packages/
- research/asr10-parameter-runtime-correction/
- tools/force_simulator/data/ASR10_FACTORY_EFFECT_EDITOR_INVENTORY_V04.json
- tools/force_simulator/data/ASR10_PC_EDITOR_PARAMETER_SCHEMA_V1.json
These are historical paths or relative search hints, not a guarantee of current
filesystem location. Locate the actual source before requesting a fresh capture.

Publish derived numerical findings to research/evidence/romNN/ on the agreed
development branch. Do not copy proprietary ROMs, firmware, EFE files, full
microprogram images, full memory/register dumps, raw captures, credentials
or private logs. Keep runtime package assets local.

Required evidence, with actual numeric values rather than prose-only status:

| Evidence | Required contents |
|---|---|
| parameter-inventory.json | Stable IDs, exact LCD labels, concise UI labels, domain/units/step, control type, applicable buses, original and host-only classification, per-variation defaults; split compound LCD fields |
| routing.json | Physical input/output serial pairs, signal topology, internal dry/wet and summing paths, program identity/rate, verified isolated input behavior |
| initialization-summary.json | Package/checkpoint identity, relevant selected GPR values at RUN boundary AND settled startup, ordered startup updates, event timing and provenance |
| dsp-register-usage.json | Selected decoded operand relationships, fixed-point arithmetic, accumulator behavior, delay memory read/write relationships, relevant feedback and modulation consumers |
| per-control evidence JSON | Selector/handler, raw domain, display-to-raw conversion, operation arguments, ordered destination/value groups, concrete before/after/restored values, DSP commit/use, coupled state, direction, timing, legal limits |
| source-index.json | Exact local source paths, capture identifiers/hashes, scope, evidence confidence, missing sources |
| README.md | Short index and unresolved blockers only; do not duplicate all JSON |

Use descriptive per-control filenames; ROM-10 has reverb-decay.json,
low-frequency-decay.json, ddl-feedback.json and modulation.json as examples.
Reuse existing reports or a combined family report when the same calculation
is shared. Do not create irrelevant ROM-10-specific placeholder reports for
every slot.

For each unresolved control, recover numeric anchors at minimum, default,
maximum and representative interior points in both directions where practical.
For coupled parameters vary one with the other fixed, then repeat at another
peer setting. Export the actual ordered register group, not just a register
list. For indirect firmware state, trace through the scheduled writes to
the DSP consumer and distinguish transient from settled values.
Check whether any variation changes program, memory layout, routing or
initialization beyond editor values. Do not assume identical program identity.

Full-domain exact recovery is preferred, but a bounded provisional mapping
with identified destination and documented assumptions can be implemented
for immediate user listening. Do not require exhaustive desktop testing
before delivering such a candidate. Do not invent register destinations.
Missing evidence should state a concrete next probe, not trigger another
generic report. New captures only when existing evidence is insufficient.

## 4. Production architecture

- Use the original ES5510 factory program and reference-rate processing.
  Do not replace it with a modern reverb/delay approximation.
- Reuse include/trollfx/factory_program_controller.hpp,
  src/factory_program_controller.cpp and src/es5510_factory_runtime.cpp.
  Current controller supports exact points, arithmetic encoders, directional
  encoders and paired encoders. Five encoded writes are currently supported;
  extend only where evidence requires it. Do not duplicate a handler because
  a different slot uses different register destinations.
- Map real internal DSP audio controls with their full original ranges,
  including internal LFO, chorus, detune, delay, feedback and dynamics.
  Original external performance-source selectors/amounts are inventoried
  but intentionally omitted from production UI/runtime: use direct host
  automation, Q-Links or MIDI mappings in the host instead. Do not remove
  internal DSP modulation. Record variations that need host automation to
  reproduce their original performance response.
- One original DSP instance per effect instance. Multiple original bus inputs
  feed their verified serial pairs; do not pre-sum or assume BUS number=SER.
  Use independent send levels and solos where useful. Host wet/dry and bypass
  remain distinct from internal bus mixes.
- Variation selector uses complete observed factory defaults. Independent
  edit buffers where the original supports them; serialize all buffers and
  active index. Keep host controls global. Verify host display and audible
  recall. Use one program instance only when compatible across variations.
- Use concise, consistent UI labels (R, C, D, FB, B1/B2/B3 etc.), stable IDs,
  no meters disguised as sliders, no no-op controls. Preserve automation IDs.
- No allocations, file I/O, locks or unbounded work in the audio callback.
  Share immutable tables and assets; delay/instance state stays independent.
  Keep production free of diagnostics and full emulator/editor dependencies
  except where required by the original DSP runtime.
- Goal: canonical machine-readable definition drives Windows VST3, Force
  VST2/touchscreen and packaging. Current ROM-10 desktop wrapper and variation
  defaults are hand-authored reference implementations, NOT proof that the
  generator already consumes every field. Consolidate once into the shared
  generator before scaling; avoid a separate handwritten wrapper per slot.

## 5. ROM-10 reference and known limitations

Read the actual working sources and curated evidence:
- plugin/source/rom10_effect_plugin.cpp
- include/trollfx/rom10_factory_mapped_handlers.hpp
- include/trollfx/rom10_decay_feedback_preview.hpp
- include/trollfx/rom10_variation_modulation.hpp (V0.5 variation buffers only)
- research/evidence/rom10/
- plugin/rom10-routing.txt

ROM-10 uses BUS1/SER0 chorus then shared reverb, BUS2/SER2 shared reverb,
BUS3/SER3 independent delay, output SER1. Functional signal flow is a
reconstruction; exact dry/wet summing points are not fully decoded.
Decay and LF decay share five writes: 6E, 6C, 71, 72, 73. HALL's 5B,
03, 04, 05 are not ROM-10 destinations. GPR 06 is delay regeneration at
PC 14; operation indices 60/00 are NOT direct GPR addresses.
V0.4 uses provisional full-range decay/LF quantization and direct steady-state
feedback writes; listening approval is not full firmware equivalence.
V0.5 retains 15 audio controls + Var + eight host controls. WHEEL-DELAY
base feedback=0; original wheel-driven feedback requires host automation.
V0.5 preserves prior IDs and stores all four variation edit buffers.
The original firmware feedback smoothing, full-domain equivalence,
variant-specific initialization and host synchronization remain unverified
unless later concrete evidence records otherwise.

## 6. Release and acceptance

ChatGPT: implement accessible production source, review actual diffs, add
focused tests, commit to isolated branch. Codex: export missing evidence,
compile/install separate Windows VST3, report actual build and test results.
User: Ableton listening first, then Force on explicit authorization.

Quick checks: compile/load, finite audio, real wet output, complete control
inventory, full legal ranges, intended parameter writes, routing isolation,
variation switching/edit persistence, host display and state restore. Tests
must execute in Release (not disabled assert). Preserve earlier bundle.
No Force deployment until requested. Q-Link assignment is a later integration
task; touchscreen and automation must work independently.

Report exact branch/commit, build target, installed path/hash if available,
what was actually tested, provisional mappings, and outstanding limitations.
Distinguish compile pass, desktop numeric pass, user listening approval,
and physical Force approval. Never equate one with another.

Next effect: ROM-35 EQ+FLNGR+DDL is the previously selected complex pilot.
Start from its own inventory and evidence, not ROM-10 register assumptions.
