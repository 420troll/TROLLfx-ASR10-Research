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
