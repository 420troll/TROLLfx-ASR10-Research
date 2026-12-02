# ASR-10 essential research checkpoint — 2026-12-01 Pacific
Purpose: one entry point for production ChatGPT, independent research ChatGPT/Codex and build Codex. Preserve verified observations, original tables and accepted listening baselines. Do not treat an estimate or a source candidate as recovered firmware. No new DSP implementation is implied by this checkpoint.

## Pinned sources (immutable commits)
- Numerical analysis: 4e091916fc4a3a0de963129bfa1180faf5a01547 (branch base; evidence JSON already present).
- Local firmware evidence: a5a8de750e629891a751fb0380a5122e5819765d. Newer selector09 operands and detector bindings; consult original pinned paths, not old summary status.
- Independent calculation audit: b6360baeced3baecb5af4b617c1bb6ba1b020ad8.
- Targeted production revisions: 913848fa63e95b73af265fcda7eff7dae89eee1d.
- Consolidated production preview: 49462a937e769217226ef38016501bcc83fca2a6 (not reference sound).
- Pre-consolidation final batch: 3a417d74ed048c492217963104e5844c1279ad84.

## Accepted numerical scope (not full-effect accuracy)
All JSON paths below relative to research/evidence/ on the numerical checkpoint unless specified. Read the complete source, including limitations, before implementation.
| Family | Matched/observed | Essential source |
|---|---:|---|
| Delay address calculations | 32/32, 12 bindings | CHATGPT_FINAL_BATCH_DELAY_RATE_IDENTITY.json |
| Delay feedback raw words | 8/8 | same |
| Reverb raw/display transform | 90/90 | CHATGPT_REVERB_RAW_DISPLAY_AUDIT.json |
| Quadratic decay arithmetic | 12/12 | CHATGPT_REVERB_COEFFICIENT_FAMILY_AUDIT.json |
| Pitch pan full-volume pairs | 8/8 | CHATGPT_SHARED_PAN_MIX_SINE_TABLE.json; CHATGPT_BATCH05_PITCH_TABLE_FAMILIES.json |
| Shared sine table direct words | 84/128 (65.625%); 84/84 direct matches | CHATGPT_SHARED_PAN_MIX_SINE_TABLE.json |
| Shared pan/mix observations | 24/24 | same (includes pitch observations, do not add counts) |
| Pitch table audit | 26/26 rows, 20 distinct | CHATGPT_BATCH05_PITCH_TABLE_FAMILIES.json |
| Nonlinear gain | 20/20 | CHATGPT_FINAL_BATCH_DISTORTION_VCF_SPEAKER.json |
| Filter scalars | 18/18 | same |
| Signed EQ gain | 12/12 | same |
| EQ Q | 18/18 table entries; 34/34 transactions | CHATGPT_EQ_Q_FULL_DOMAIN_VALIDATION.json |
| EQ frequencies | mid 34/34, bass 20/20, treble 24/24 | CHATGPT_ORIGINAL_EQ_FREQUENCY_TABLES.json |
| Cutoff smoothing | 12/12 observed updates | CHATGPT_ROM12_CUTOFF_SMOOTHING.json |
| Rotary acceleration | 65/65 one ramp only | CHATGPT_BATCH05_ROTARY_STATE_AUDIT.json |
| Batch05 modulation rate | 8/8 anchors, original table at 0xfb5f08 | CHATGPT_BATCH05_MODULATION_DELAY_FAMILIES.json |
| Batch05 signed scalars | 14/16 (87.5%); retain exceptions, not accepted full family | same |
| ROM07/08 rate | 100/100 variation-1 displayed domain | rom07/coefficient-calculations.json and rom08/coefficient-calculations.json at local evidence pin |
| Guitar lowpass | 10 original discrete settings (production integration); do not promote continuous preview | production pin and local evidence |
| Detector HP/LP | destination bindings only | shared-calculations/detector-filter-register-bindings.json at local evidence pin |

Prior dashboard's nine selected counts total 269, all matched. These are scoped observation counts, not independent trials or percentage of total firmware recovered. 50/50 registered source candidates; 670 mapped controls in consolidated V1.0.1; 49/50 slots have named LCD variation sets. No global original-equivalence percentage established.

## Standalone audio baseline (user reports, not certification)
User reports broad listening across the 50 standalone candidates; do not mark every control or effect approved without a specific report. The user noticed unusual behavior after consolidation and UI introduction. Treat standalone versions as comparative references, not the consolidated preview.
- ROM07 standalone listening pass: 6c68d8497d01b8f4a21bc8de540223125d087153 (later consolidated phaser inaudible).
- ROM25 standalone V0.3: 8652c892510fe5cac6f2867298eb61ba78bc65c7 (panning, exposed controls and presets passed).
- ROM35 V0.3: e0e6befd5549ff541a669ff3507ad6972b130508 (listening pass).
- ROM42 standalone: 16aee6bbc5e6a0b89964602d93b93a302fe9d5dc (all exposed controls/presets passed).
- Hall corrected: fd23c361e73cc690496f6aea960bdcd9f9568bda (approved; preserve).
- Standalone batch branch heads: 01 a70306b83836117c545fcac498ac0c2fb90b1682; 02 7b7e3846a99f69dd7e333f51649e758672962420; 03 84697273ec14650b73e1e48fc9e6b8104baadd12; 04 d61cad11a8d8a7a82fdecd17a06c304346b95c41; 05 c2c3d0ef312859dd52d23ea375f0c5e3f4160075; 06 3a417d74ed048c492217963104e5844c1279ad84. These are branch tips, not verified installed binary pins. Batch05 scan hang was reported; distinguish installed revisions from heads.

## Regression investigation before new coefficient guesses
1. Compare standalone and consolidated original program/asset hashes, actual clock, input/output serial pairs, gain, initialization schedule, initial GPR/DRAM state and parameter writes. Use identical signal and settings; compare renders and tails at same latency. ROM07 one-port vs ROM37 legacy split is a concrete difference, not proof of cause.
2. Trace UI gesture -> stable ID -> native value -> active slot -> queued/applied GPR -> DSP consumer. Compare host automation against custom UI. Check normalized endpoints, signed values, bank synchronization, selection and variation recall. ROM37 center/width/feedback ringing: sweep isolated controls at safe levels, compare standalone and original firmware; investigate interactions and internal oscillator bounds. Do not add arbitrary clamps to conceal errors.
3. ROM07 depth GPR88 initialization candidate and Hall-style LF clamp are provisional; isolated depth edits and full coupled raw sweeps still needed. Detune raw q*128, not display+constant. ROM37 rate table already recovered; integrate rather than repeat extraction. Width observed discrepancy needs direction-aware raw state. Preserve exact original register destinations per ROM.
4. Recover complete factory variation state only where missing; observed display settings can be labeled captured settings. Native external modulation assignments and sidechain deferred by user; internal CPU modulation must be recovered.
5. Use shared formula/table families with per-ROM bindings; no two-point restrictions, no speculative claims of complete mapping. Keep accepted releases untouched. Publish exact source pins and actual build/listening outcomes.

## Scope and exclusions
This is a curated index, not a duplicate repository or a new executable. Existing evidence files remain in their pinned histories; no private firmware, captures, binaries, generated previews, or speculative coefficients copied into this checkpoint. The parent branch contains historical research including provisional material; only the scoped findings above are accepted for intake. Do not merge the whole parent into production. New work should cite source commit, file, raw/display domain, calculation, ordered writes, consumer and test scope. Research extraction only for gaps after integration audit.
