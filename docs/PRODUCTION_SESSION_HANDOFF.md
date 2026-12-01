# TROLLfx ASR-10 — Current production handoff (2026-12-01)

## Current state

All 50 factory ROM slots have Windows source candidates. Final combined Batch06 (13 effects) replaces separate Batch06/07. This is source coverage, not a claim of 50 compiled, installed or audio-approved plugins.

| Group | ROM slots | Source / handoff status |
|---|---|---|
| Earlier standalone | 07,08,10,35,42 | Previously published; mixed listening status |
| Batch01 | 06,25,33,34,36 | Prior listening reports; ROM25 V0.3 panning approved |
| Batch02 | 14,15,16,18,19 | Broad positive listening feedback; B1/B2 uncertainty |
| Batch03 | 20,21,22,23,24 | Source published; precise listening results not confirmed |
| Batch04 | 28,29,30,43,44,45,46,47,48,49 | User broadly approved audio; missing filter frequency controls |
| Batch05 | 09,26,37,38,39,40,41 | Source/handoff 351aa81; listening/installation not confirmed here |
| Final Batch06 | 01,02,03,04,05,11,12,13,17,27,31,32,50 | Source 7058aaf; build handoff edb0518; compilation pending |

Unique slot count 50. Final branch chatgpt/pc-batch-06. Read docs/PC_BATCH06_HANDOFF.md first for current build instructions and limitations. Original approved Force builds are separate from PC approval. Prior notes that refer to separate Batch07 or incomplete final definitions are historical.

## Standing procedure

Production ChatGPT owns source development, numerical analysis, independent review, integration and pinned build handoffs. Research ChatGPT handles shared numerical families, evidence audits and mathematical recovery. Research Codex handles private local original firmware extraction and emulator traces only where unavailable to ChatGPT. Build Codex compiles/installs using existing validated private assets and reports exact results; no unrelated research or redesign. User conducts actual listening/hardware tests. Build candidates promptly; do not require full-domain equivalence or extended desktop tests before listening. Preserve working binaries, tags, source pins and private asset provenance. Never claim compiled, installed or hardware approved from static source checks. Version fixes independently. No autonomous background development implied.

Keep common original ES5510 runtime, bounded parameter-write groups (8), unique per-ROM identity, simple host controls and definition-driven interfaces. Prefer one-bus delay insert, verified parameter destinations and legal full ranges. Use provisional bounded calculations only where evidence supports them; omit unknown destinations. Preserve factory initialized values for unmapped controls. Separate physical rate, program length and address slope. Record actual installed artifact hashes and per-ROM feedback. Do not publish private ROM images/checkpoints. 

## Outstanding research after final batch

Current research branch research/chatgpt-numerical-families at 4b3955a; local evidence research/all-rom-firmware-evidence at 496c0dc at last check. Read docs/PC_BATCH04_V02_FILTER_RESEARCH_REQUEST.md (60e29cd), docs/PC_BATCH05_NUMERICAL_RESEARCH_REQUEST.md (ee6569c), docs/PC_FINAL_COMBINED_BATCH_PLAN.md (2edf6ba), docs/PC_BATCH06_HANDOFF.md (edb0518).

1. Resolve actual rate/program identity and delay addressing ROM02/03/04/05; complete ROM02 variation defaults. Confirm B1 single-input routing and feedback behavior.
2. Recover ROM09 rotor host state loop, fast/slow/inertia; ROM38 all eight LFO coefficients/spread; ROM39–41 exact coupled pitch, panning; ROM26/37 missing controls.
3. Complete guitar low-pass eight-write groups ROM28–30, other missing filter destinations ROM43/48/50, ROM46/47 high-pass, ratios and detector routing. Do not rebuild working Batch04 until focused update.
4. Recover ROM11–13/27 filter/VCF resonance, distortion bypass, modulation source/range and continuous host-side updates. ROM31 cabinet variation state and routing, ROM32 input trim.
5. Reverb LF/decay accuracy, missing bandwidth/diffusion/retrigger/reflection controls; true raw-state preservation, B1/B2 routing and complete factory variations across all slots.

Reuse already recovered EQ frequency/Q, nonlinear gain, gain/threshold and envelope tables. Publish incremental implementation-ready formulas and evidence with provenance and verification counts; no duplicate extraction. New production versions should be targeted to user-observed issues and verified research, preserving accepted releases. The final release is a listening candidate collection, not the end of accuracy work.

## Next active session

Check actual Batch05 and final Batch06 build/install reports; resolve exact compiler/package failures first. Collect listening feedback by ROM. Integrate new verified filter/rotor/pitch evidence into separate revisions as appropriate. Source branch head advances only through explicit active work.

## Installation / scan diagnostic update — 2026-12-01

Build Codex report, user supplied: all 20 Batch05/06 VST3 bundles installed at `C:\Users\Gamer\AppData\Local\Programs\Common\VST3`; each passed separate timeout-protected Pluginval cold/warm load. No hangs, crashes, asset failures, initialization failures, or relevant class-ID collisions identified. All 20 temporarily isolated then restored; previous plugins preserved. Ableton logs record completed full-root scans with new bundles present, including discovery of all seven Batch05 plugins. Original hang not reproduced. A fresh host-triggered Ableton scan after restoration remains unverified. ROM26/37 folder labels differ from generated names but both enumerate with distinct class IDs. No rebuild or DSP changes warranted by this diagnostic. Evidence: chatgpt/pc-batch-05 commit c2c3d0ef312859dd52d23ea375f0c5e3f4160075, docs/PC_BATCH05_06_SCAN_DIAGNOSTICS.md.

Status supersedes earlier pending Batch05/06 installation notes: installed and independent loading passed per Build Codex, actual installed hashes not supplied in user report, listening/functional approval remains separate. Next: fresh Ableton rescan; if successful, proceed with per-ROM listening. If it hangs again, capture Live log and scanner process state before modifying binaries. Preserve current installation. Targeted V0.2 work remains separate at chatgpt/post-batch06-revisions (913848f), not yet built/listening-approved.
