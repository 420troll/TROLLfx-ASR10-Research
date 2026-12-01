# TROLLfx ASR-10 development workflow — standing project instructions

Established and updated 2026-12-01 by the user and ChatGPT. Applies to all 50 ASR-10 effects, the shared reference engine, Windows VST3 and Akai Force projects unless the user changes direction. Read this file at the start of future project chats. This is the canonical workflow, not a requirement to complete firmware research before releasing a listening preview.

## Four roles: one ChatGPT, two Codex agents, one user

| Role | Responsibility |
|---|---|
| ChatGPT | Own numerical analysis, research direction, cross-ROM comparisons, production architecture, C++ implementation, source review, GitHub commits, batch planning and handoffs. Do directly everything accessible through connected repositories and tools. |
| Codex 1 — consolidated firmware laboratory | Access private local firmware, captures, emulator and instrumentation. Supply missing numerical operands, memory reads, lookup tables, ordered writes, initialization and routing evidence. Work ahead of production across all 50 ROMs. |
| Codex 2 — build and installation | Compile, link, package and install ChatGPT's committed plugins using the existing Windows or Force toolchain and validated local assets. Preserve prior installations. Report actual build failures and paths; do not independently redesign mappings or launch firmware research. |
| User | Test actual audio, parameter behavior, ranges, variations, routing and usability in Ableton or on Force. Accept usable effects or identify concrete issues. User decides whether a revision is worthwhile. |

Different ChatGPT conversations can divide analysis and development, but they are the same logical ChatGPT role: share evidence and commits, avoid duplicate work, and do not introduce another autonomous research Codex. Keep the dedicated ROM35 research session paused. Additional agents only by explicit agreement for a genuinely distinct need.

## Production loop — batch-first, listening-first

1. ChatGPT checks the existing consolidated evidence and the latest approved source; do not ask the user to paste material already accessible on GitHub.
2. Select related effects with reusable calculations and known register destinations. Prefer batches of approximately five when evidence supports them; smaller batches or individual builds are appropriate for new families.
3. ChatGPT derives bounded full-range preview mappings, distinguishes inferred from recovered calculations, retains each original ES5510 program and its effect-specific register destinations, and publishes source with distinct plugin identities and a pinned commit. Reuse the common engine, frontend and generator; avoid copied wrappers and new frameworks.
4. Use concise readable plugin/parameter names (prefer under ten characters for controls), sensible units, four factory display-default variation presets where available, and host notifications so preset recall updates Ableton controls. Default dynamics previews to 100% wet where appropriate. Defer custom UI, meters and Q-Link work unless needed.
5. Build Codex receives one short compilation/installation job per batch: repo, branch, commit, CMake option/target, existing asset paths. Reuse the working build configuration; disable optional post-build VST3 validators (including the pwsh.exe dependency), standalone regression and offline audio tests by default for experimental releases. Required compilation, linking, packaging and basic installation checks remain necessary. Run targeted diagnostics only when an actual problem warrants them. Never claim a binary was built or installed until reported.
6. User listens and tests. Record acceptance as a distinct status; preserve exact approved versions and do not initiate revisions for accepted effects unless the user asks or a concrete serious fault warrants discussion. Move forward on the next batch.
7. If something fails, investigate the actual symptom, change only what is necessary, and preserve a rollback. ChatGPT handles source fixes; build Codex recompiles and installs. Research Codex supplies missing local evidence only if necessary.

## Research loop — implementation-ready numerical evidence

Keep research and production parallel. The research agent's goal is to unlock future effect families, not perfect previously accepted plugins or produce documentation for its own sake.

- Search existing private captures first. Extract effective lookup addresses, memory-read values, raw stored parameter operands, descriptors and operation arguments, arithmetic intermediates, ordered DSP register destinations and final coefficients; distinguish parameter edits from continuously evolving DSP state. Use null for unknowns.
- Prefer direct table extraction or strategically chosen minimum/default/maximum and intermediate points. Avoid exhaustive sweeps when a deterministic law or table is available. New local experiments only for missing fields that would affect implementation. Reuse the working headless emulator and private captures; avoid unnecessary WAV renders, repeated all-50 discovery, index churn and re-exporting the same observations.
- Join compact machine-readable records by ROM, variation, control, displayed value, raw value, direction, capture batch, dispatch number and CPU cycle, including coupled context and source provenance. Publish actionable evidence incrementally. Keep proprietary firmware and private raw captures local.
- Do not limit research to selector 09. Shared selector or descriptor identity is not proof of identical conversion, destination or downstream semantics. Check effect-specific signedness, rounding, scale, sample-rate, coupling, direction and variation dependencies.
- ChatGPT handles mathematical interpretation, cross-ROM comparisons and implementation. Codex 1 provides the local observations that ChatGPT cannot access directly.

### Current priority families

| Priority | Family | Research focus |
|---|---|---|
| 1 | Reverbs ROM14–24 | Decay and LF decay, diffusion, damping, bandwidth, pre-delay, reflections, envelopes, hold time, balance and routing. |
| 2 | Dynamics ROM43–47 | Threshold, gain, attack/release, gate hysteresis, ratio, key routing. ROM42 preview timing candidate max(0, 0x800000 - floor(281000000 / time_us)) matches five 10–200 ms observations; do not repeat those points unnecessarily. |
| 3 | EQ/filter ROM33–36, 42, 46–49 | Shelf and mid frequency/Q, signed coefficient transitions, gain, EQ trim, high/low pass. |
| 4 | Modulation/pitch ROM09, 37–41 | Rate tables, width/depth/center, coupled calculations, feedback, rotor and pitch behavior. |
| 5 | Distortion/guitar ROM11–13, 27–32 | Gain staging, drive, filters/resonance, speaker simulation and output level. |

Research starting point reported by the other ChatGPT: commit 2176255 on chatgpt/all50-calculation-family-audit, 1,334 selector-09 snapshots, five descriptor words and 310 joined transactions. Inspect the actual current branch before relying on these counts. Extract the effective lookup addresses and memory-read values associated with the snapshots. The descriptor A3+8 alone is insufficient.

Secondary low-cost gaps: ROM07 phase depth, ROM34 left echo, ROM25 missing tap level/pan, ROM06 chorus mix conversion, EQ trim and physical serial/bus routing. Retrieve from existing captures if available; do not block production or reopen accepted effects solely for these.

## Frontline signal-routing lessons — PC and Akai Force

User direction: ordinary insert effects should accept one stereo host input and offer meaningful musical controls, not raw ES5510 serial-port selectors. Apply this design to both Windows VST3 and Force wrappers, subject to actual routing and hardware validation. Keep diagnostic port selection internal or in a separate research build. Do not retroactively change approved effects without a concrete reason.

ROM25 user observations: with Input=Factory, B2 Mix audibly changes the effect, but B1 and B3 Mix are not clearly audible. Pan direction was reversed (negative must be left, positive right); ROM25 V0.2 source reverses the two exposed pan controls, pending build/listening confirmation. A level at zero did not silence the expected echo; exact control and signal path remain unresolved. The remaining Batch 01 effects generally worked in the user's listening tests. Preserve them. These are listening observations, not proof of original hardware topology.

### Shared insert architecture

- One stereo host input and one stereo output. Preserve each original ES5510 program. The current exclusive Factory/SER0/SER2/SER3 selector can leave original bus paths unfed. Factory means the validated package's default selected serial input; it does not establish complete original ASR-10 bus routing.
- Candidate design: distribute the stereo input to the relevant original DSP input ports simultaneously, with appropriate gains/headroom, and retain independent original bus wet/dry controls where they have distinct audible functions. Do not assume every port must be fed or that each bus corresponds to one delay line. Distinguish host input send gain, original bus wet/dry coefficient, tap output level, regeneration, pan and final host wet/dry mix. Avoid duplicate dry paths, summed gain buildup and unintended feedback.
- Existing FactoryProgramController::setInputBusLevel and process_stereo_insert_buses (include/trollfx/stereo_insert_adapter.hpp) already support simultaneous stereo input distribution; reuse rather than rewrite the runtime. Inspect each effect's actual port directions, DSP consumers and output routing before selecting ports. Keep single-input effects simple. Dynamics/keyed effects may require distinct main and key inputs, not indiscriminate fan-out.
- Apply the same routing profile and coefficient mapping to PC and Force, with platform-specific host adapters only. On Force retain supported stereo insert behavior and available host routing; do not assume extra physical audio inputs are exposed by the plugin API. A PC pass does not automatically validate Force routing.
- Test by ear using one isolated input or bus at a time when needed, with host Mix=100%, clear level settings and known source. Then test simultaneous feeds at conservative gain. User-facing controls should produce predictable audible results; negative pan is left, positive right. Level=0 must silence the selected contribution, not necessarily other taps, dry signal or feedback already in the network. Do not hide a wrong mapping with global output muting.

### Targeted research requests for Codex 1

Use existing private captures first. For ROM25, prioritize a compact signal-flow record: SER0/2/3 input L/R to original bus mix GPRs and their first actual DSP consumers, then to four delay/tap paths and stereo output; verify any dry bypass and feedback paths. Record original variation/init context and serial control direction, instruction index and actual operand roles, not just matching register number or generic trace tags. Distinguish bus-to-tap topology from host adapter policy. Recover all four level and pan destinations (currently T1 level and T1/T3 pan exposed), including output contribution at zero and negative/center/positive pan. Identify whether an observed zero-level write changes actual output gain or another state value; separate main delay and echo in ROM33/34/36. Use targeted isolated routing/impulse probes only if existing evidence cannot answer these questions. Publish numerical observations and routing edges with provenance; ChatGPT performs analysis and source changes. Reuse this evidence schema for other multi-bus effects, especially combination reverbs/delays and keyed dynamics. Do not launch new broad sweeps or reopen approved effects merely to achieve perfect numerical equivalence. Continue the other priority research families in parallel.

## Evidence and acceptance policy

Maintain distinct statuses: inventory known, observed numerical anchors, provisional calculation, verified full-domain calculation, verified routing, source published, binary built/installed, user listening-approved. A listening pass is not proof of bit-exact firmware equivalence, complete parameter coverage, or Force approval. Inferred mappings may be used for listening previews when explicitly identified and safely bounded. Do not impose exact-point-only limits or unnecessary certification gates on practical releases. Never invent register destinations where evidence is insufficient; omit or clearly identify provisional reuse.

Preserve the hardware-first policy for Force releases, and use PC listening as a fast development stage. Do not treat PC approval as automatic Force approval. Maintain separate development branches, immutable approved commits and private asset provenance. At each handoff ask: **Can ChatGPT do this directly?** If yes, do it. If not, request the smallest necessary local evidence or execution.

## Current production checkpoint — 2026-12-01

| ROM | Effect | PC state | Source commit / branch |
|---|---|---|---|
| 35 | EQ+FLNGR+DDL V0.3 | User listening-approved, no revisions requested; long labels noted | e0e6bef / chatgpt/rom35-pc-v03 |
| 07 | PHASER+REVRB V0.1 | User listening-approved | 6c68d84 / chatgpt/rom07-pc-v01 |
| 42 | EQ+CMPRESSOR V0.1 | User reports all exposed parameters and presets working in Ableton | 16aee6b / chatgpt/rom42-pc-v01 |
| 08 | FLANGER+REV V0.1 | Source published; listening feedback not established here | de9ec23 / chatgpt/rom08-pc-v01 |
| 10 | CHOR+REV+DDL V0.5.1 | Earlier PC variation recall tested; Force test still requested | 289e6c7 / chatgpt/rom10-v05 |
| 33,34,36,06 | PC Batch 01 | User reports other effects generally worked; preserve | a70306b / chatgpt/pc-batch-01 |
| 25 | Multitap DDL V0.3 | User listening-approved: split stereo bus feed, exposed controls, presets and corrected panning work | 8652c89 / chatgpt/rom25-pc-v03 |

Batch 01 uses shared C++ frontend, shared coefficient header, generated per-slot identity and one aggregate target: ASR10_PC_BATCH01=ON, TrollfxASR10PCBatch01. See docs/PC_BATCH01_HANDOFF.md. Previous approved HALL, ROOM and SMALL PLATE Force effects must remain preserved.

## Latest production checkpoint and next research assignment

ROM25 V0.3 passed the user's Ableton listening test. Preserve this release. Simultaneous stereo distribution to all three configured serial input ports (33% amplitude each in this preview), no raw port selector, and corrected pan are a successful host insert design for ROM25. Reuse the principle for future applicable multi-bus effects; choose appropriate ports and gain per effect, avoid indiscriminate fan-out to detector/key inputs. The original internal bus topology and missing tap controls remain separate research questions, not grounds to reopen the accepted release. Force still needs its own listening confirmation.

Next candidate batch: ROM14 Small Room, ROM15 Large Room, ROM16 Hall Reverb2, ROM18 Large Plate, ROM19 Reverse Reverb. Existing published data already establish 20 destination/control-specific selector-07 offset groups (56 observed writes, some duplicate captures); see research/evidence/CHATGPT_REVERB_BATCH02_OFFSET_AUDIT.json at b068a23. Candidate equation ((30 * display_ms + offset_words) << 8) modulo 24 bits matches all these observations; actual memory limits and full domains still need confirmation. ROM19 hold/attack/release use small approximately inverse-time coefficients, not the compressor's near-unity smoothing coefficients.

Research Codex: prioritize existing raw decay display/index tables and operation-stream args for ROM14–16/18, detune-rate/depth lookup, missing reflection send/level and balance destinations, ROM19 hold/attack/release table and trigger scale, and delay memory bounds/wrap. Supply compact numerical data and variation provenance. Do not repeat captured offsets or broad sweeps. Extend families across ROM20–24 when inexpensive.

Other ChatGPT's treble audit a891d05 on chatgpt/all50-calculation-family-audit matches eight measured frequencies across nine ROMs within 1 LSB. Use a shared signed coefficient implementation in new development, preserve observed anchors, and recover actual 14/15 kHz endpoint behavior before assuming the bilinear formula beyond Nyquist (~14.881 kHz). Do not revise accepted plugins solely for this refinement. Continue bass-frequency, gain/level and envelope numerical analysis on GitHub, not in redundant local Codex assignments.

## Reference locations

- Consolidated evidence: research/all-rom-firmware-evidence.
- Shared calculations: research/evidence/shared-calculations/calculation-families.json.
- Independent audit and canonical workflow: chatgpt/rom35-numerical-audit-1321f9a.
- ROM35 dedicated branch preserved: chatgpt/rom35-v01, source 1fe8973.
- ROM35 numerical audit 674eef7, feedback audit 31553fa, dedicated branch handoff 5800491.
- All-50 calculation-family audit: chatgpt/all50-calculation-family-audit, reported checkpoint 2176255.
- Production batch: chatgpt/pc-batch-01, a70306b.
- ROM25 pan correction and listening feedback: chatgpt/rom25-pc-v02, ac68792; docs/PC_BATCH01_LISTENING_FEEDBACK.md.

These are pinned starting references, not claims that the commits remain the latest heads. Check current branch heads before resuming. Update this workflow note when the team changes process or establishes new standing decisions; maintain acceptance status separately from technical verification.

**Default: ChatGPT develops and directs research. Codex 1 supplies inaccessible numerical evidence. Codex 2 builds and installs. User listens and approves. Batch, preserve, and move on.**
