# Codex One restart handoff

## Verified baseline
Repair branch: fix/factory-parameter-completeness; tested baseline f657035685879987de8a22536983eb1c4cfa49e8.
Local WSL worktree: /home/gamer/worktrees/asr10-parameter-completeness.
Do not reset, clean or overwrite other worktrees or previously approved packages.

User-run checks: Python factory batch test generated 50 definitions; portable Release build and state serialization test passed; ROM-07, ROM-08 and ROM-42 candidate builds passed (31.84, 32.09, 29.71 seconds). These are build results, not sound-quality approvals.
Catalog: 594 effect-specific entries, four implemented in the generic batch, 47 mix-only targets. Shared controls and cross-referenced controls are separate; structural variation entries are not necessarily DSP knobs. Existing specialized controllers are not represented by this generic count.
Native audio report: phase_rate, flange_rate and flange_depth had zero measured difference across tested settings; comp_ratio had 0.114892 min/max RMS difference. Host mix response detected for all three. Zero detected modulation is not proof of a particular root cause.
Windows builder is in progress per user; no completed VST3 binary or listening verdict confirmed yet. Windows engine checkout must preserve LF bytes for mapping provenance SHA-256 checks.

## Workflow (user acceptance first)
Build loadable Windows VST3 candidates early, with all recovered controls and basic editor, and hand them to the user for Ableton listening. Do not delay delivery for comprehensive numerical validation. Use quick compile/load and finite-output checks; disclose unresolved controls. Follow with Force validation. Preserve approved HALL, ROOM, SMALL PLATE and other accepted versions, and existing Dual Delays work. No forced merges or installations. Defer Q-Link work and decorative UI.

## First implementation priorities
1. Reconcile Windows pilot with the same portable engine and generated mappings; check the user's current build result before duplicating work. Keep the Windows adapter thin; preserve existing ROOM/SMALL PLATE installations and unique plugin IDs.
2. Recover missing parameters in batches from existing original firmware captures, handler families and lookup tables. Start with internal reverb mix and modulation center/width/feedback/depth for ROM-07/08 and compressor threshold/gain for ROM-42. Recover shared HALL-derived controls where evidence supports them. Distinguish exact, provisional and unmapped. Do not invent register destinations or claim coverage from labels alone.
3. Investigate modulation routing, initialization and ongoing firmware updates by comparing original reference engine and standalone behavior. Use user listening feedback early; do not assume a root cause.
4. Make each reusable mapping feed both Force and Windows build pipelines. Keep one ES5510 engine, compact immutable tables, no callback allocations. Test >16 controls and >4 writes per group once, as focused regressions, not a repeated release gate.
5. Produce a small batch of useful candidates at a time; report exact paths, commit, implemented/missing controls, build result and listening questions. User is primary acceptance tester.

## Avoid duplicated work
Read AGENTS.md, existing mapping evidence and local research before making new captures. Reuse the 50-slot discovery and handler index; private assets remain local. Check current Git status and worktree inventory before modifying anything. Do not repeat completed discovery or create new frameworks unless a concrete blocker warrants it. Do not silently replace original DSP with approximations.

## Effect-complete development policy (user clarification)
The development unit is a complete factory effect, not a single parameter. Recovering one parameter is a research milestone only. Do not advance the production effect queue or claim an effect is complete because a binary loads, a host Mix responds, or one mapped control works. Existing partial candidates remain available for early listening and targeted diagnosis, explicitly labeled incomplete.

For each effect:
- Inventory every original editable field, all applicable cross-referenced and shared controls, variations, modulation sources/destinations and ranges, units, defaults and dependencies. Distinguish structural selections from DSP parameters and host convenience controls. Document applicability and unknowns.
- Recover the complete editable set from original firmware evidence, using existing captures and reusable handler families first. Keep exact/provisional/unmapped classifications; provisional mappings require evidence of destination and bounded domain. Never fabricate values or expose inert knobs as functional.
- Implement the entire recovered set in the shared engine and generate both interfaces from the same definitions. Do not fork DSP by platform. Reconcile internal bus mixes, variation-dependent behavior and modulation functionality; host wet/dry is not an original parameter.
- Deliver Windows VST3 listening candidates promptly, with an explicit list of any missing or provisional controls. A partial candidate can serve a specific diagnostic or user audition, but is not a finished effect and does not justify moving the production queue to another effect.
- Complete the current effect, collect user acceptance feedback, correct defects, then perform Force acceptance and preserve the approved release. If a genuine research blocker prevents completion, record it precisely and obtain a queue decision rather than silently substituting another one-knob effect.
- Batch-recover shared parameter families across slots when efficient, but track production readiness per complete effect. No repeated exhaustive automated release gates; quick build/load/safety checks and user listening first.

Initial focus: ROM-08 FLANGER+REVERB, ROM-07 PHASER+REVERB, ROM-42 EQ+COMPRESSOR; do not rebuild approved versions unnecessarily. The current modulation controls have not produced measurable response in the reported offline stimulus, and their root cause is unresolved. Treat the complete original editable set and audible functionality as the target, not the current four mapped controls.

## Mandatory original bus routing and mix recovery
For every factory effect, inventory and recover BUS1, BUS2 and BUS3 routing and processing as applicable to that algorithm and variation, including all documented bus-specific reverb mixes, delay mixes, feedback, levels and other editable controls. Determine actual original input/output port assignments, dry paths, internal summing and default levels from original firmware/manual evidence. BUS3 may be dry or otherwise algorithm-dependent; do not invent an editable BUS3 parameter when none exists. Distinguish original internal mixes from the added host wet/dry Mix. For stereo insert plugins, preserve the original algorithm's internal routing while documenting the host input-to-bus policy; offer explicit bus selection or routing controls where appropriate, without requiring a multichannel host. Preserve previously approved single-bus insert behavior as a compatible option. Investigate whether original bus levels or input routing explain ROM-07/08 modulation non-response; this is a hypothesis, not a confirmed cause. Do not declare effect completion until applicable bus controls and routing have been reconciled and user listening acceptance obtained.
