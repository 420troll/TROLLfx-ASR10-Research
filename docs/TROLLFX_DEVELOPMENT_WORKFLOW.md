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
| 33,34,36,06,25 | PC Batch 01 | Five source targets published; binary installation and listening tests not yet confirmed here | a70306b / chatgpt/pc-batch-01 |

Batch 01 uses shared C++ frontend, shared coefficient header, generated per-slot identity and one aggregate target: ASR10_PC_BATCH01=ON, TrollfxASR10PCBatch01. See docs/PC_BATCH01_HANDOFF.md. Previous approved HALL, ROOM and SMALL PLATE Force effects must remain preserved.

## Reference locations

- Consolidated evidence: research/all-rom-firmware-evidence.
- Shared calculations: research/evidence/shared-calculations/calculation-families.json.
- Independent audit and canonical workflow: chatgpt/rom35-numerical-audit-1321f9a.
- ROM35 dedicated branch preserved: chatgpt/rom35-v01, source 1fe8973.
- ROM35 numerical audit 674eef7, feedback audit 31553fa, dedicated branch handoff 5800491.
- All-50 calculation-family audit: chatgpt/all50-calculation-family-audit, reported checkpoint 2176255.
- Production batch: chatgpt/pc-batch-01, a70306b.

These are pinned starting references, not claims that the commits remain the latest heads. Check current branch heads before resuming. Update this workflow note when the team changes process or establishes new standing decisions; maintain acceptance status separately from technical verification.

**Default: ChatGPT develops and directs research. Codex 1 supplies inaccessible numerical evidence. Codex 2 builds and installs. User listens and approves. Batch, preserve, and move on.**
