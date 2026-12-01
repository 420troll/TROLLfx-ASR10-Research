# PC Batch 06 — Final combined 13-effect V0.1 release

Source pin: 7058aaf02ad154475f5d224b17533f7accccfefc. Branch chatgpt/pc-batch-06. This supersedes the earlier six-slot Batch 06 and separate Batch 07 plans.

## Build Codex only

Use a separate Release build directory, existing working Windows VST3 SDK/toolchain and validated private factory asset root containing provider-index.tsv. Configure ASR10_PC_BATCH06=ON, BATCH06_FACTORY_ASSET_ROOT=<validated local assets>, BATCH06_RUNTIME_ASSET_ROOT=<Windows-visible assets>. Disable other opt-in batches and optional extended validation as in previous builds. Build aggregate TrollfxASR10PCBatch06. Install only these unique V0.1 bundles in the established Ableton VST3 location. Do not remove or overwrite previous versions. Continue independent targets if one fails; report source SHA, exact diagnostics, paths and per-ROM build/install outcomes. No research or algorithm changes.

| ROM | Original program | Native controls | Build target |
|---|---|---:|---|
| 01 | HALL REVERB | 7 | TrollfxASR10Rom01V01 |
| 02 | 44KHZ REVERB | 10 | TrollfxASR10Rom02V01 |
| 03 | ROOM REVERB | 10 | TrollfxASR10Rom03V01 |
| 04 | DUAL DELAYS | 4 | TrollfxASR10Rom04V01 |
| 05 | 44KHZ DELAYS | 4 | TrollfxASR10Rom05V01 |
| 11 | CMP+DIST+REV | 11 | TrollfxASR10Rom11V01 |
| 12 | DIST+CHO+REV | 17 | TrollfxASR10Rom12V01 |
| 13 | WAH+DIST+REV | 9 | TrollfxASR10Rom13V01 |
| 17 | SMALL PLATE | 13 | TrollfxASR10Rom17V01 |
| 27 | VCF+DISTORT | 11 | TrollfxASR10Rom27V01 |
| 31 | SPKR CABINET | 1 | TrollfxASR10Rom31V01 |
| 32 | TUNABLE SPKR | 11 | TrollfxASR10Rom32V01 |
| 50 | VAN DER POL | 2 | TrollfxASR10Rom50V01 |

## Source and evidence

479fde3 native mappings, 42bf9f8 arithmetic/labels review, 3734ef0 identities, 8526feb frontend, 7058aaf aggregate. 352 transaction records reviewed, 243 distinct isolated observations, 191 anchor cases, 300 checked anchor words, 110 native definitions and 49 variation/default arrays. Static checks passed for mapping IDs, defaults/ranges, reciprocal coupled peers, bounded words and identity/CMake consistency. No native compilation or audio verification performed by ChatGPT.

HALL reuses original 4bcff968 V0.4 register destinations and recovered tables in es5510_hall_v02_maps.hpp, with coupled display-based decay/LF implementation (not identical raw-state preservation to original hardware V0.4). Diffusion and direction-dependent rate/amount/damping tables retained. No claim of unchanged hardware-approved binary. ROM04/05 one validated input port only, 100% host wet default; native B1 mix, independent L/R times, feedback. Address formula (30*ms+1)<<8 ROM04, (44*ms+1)<<8 ROM05 matches captured anchors, bounds <=60001 and <=57201 words respectively. ROM02 predelay slope 44, ROM03 and ROM17 slope 30. Generator uses actual validated manifest length/rate rather than global 89/29.76k assertion. Report actual per-slot rate, active words and input port for ROM01–05; inventory timing/rate discrepancies remain unresolved. Do not override or relabel actual validated package identity. Physical delay RAM and full-domain feedback behavior unverified.

## Known omissions and provisional behavior

ROM01 HF bandwidth and bus controls not mapped; HALL raw ambiguity still needs review. ROM02 one captured display default only, other factory variation defaults missing; ROM02/03 B1 control not exposed. ROM04/05 BUS2 intentionally not exposed, B1 selected for insert, actual port-to-BUS1 semantics require listening verification. ROM11/12/13 modulation source and host ramp loops incomplete, ROM13 reverb decay missing; ROM12 static filter FC uses initial captured target only, not continuous original modulation; system feedback and full-range filter mappings provisional. ROM17 HF bandwidth missing. ROM27 VCF Q and distortion bypass not mapped; envelope timing and filter coefficient curves provisional. ROM31 output gain only: four named variation choices do not restore cabinet state (first three gain defaults identical). ROM32 input trim and B1 missing; ROM50 low-pass and B1 missing. All variations recall mapped display defaults, not necessarily complete factory raw state. Unknown bindings stay initialized rather than guessed. Research continues separately; preserve working releases.

## User test

Load each individual plugin, bypass/enable and listen at conservative volume; check delay L/R, feedback and mix; test reverbs, distortion/wah, cabinet and VCF. Report ROM, control and symptom. Do not block other installations on incomplete controls or extended desktop validation. Source coverage now 50 unique slots; compile/listening counts remain separate. No Batch07.
