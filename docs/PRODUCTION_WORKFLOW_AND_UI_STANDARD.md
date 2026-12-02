# Production workflow and editor standard — 2026-12-01

## Responsibilities
- Production ChatGPT: own research analysis, coefficient derivation, shared engine, editor model, coding, GitHub publication, source audit and handoffs.
- One Codex: compile/install exact source pins on Windows and Force, perform local-only asset/firmware capture when explicitly requested, report results and errors. No parallel research agents needed by default. Do not independently rewrite approved DSP or UI to fix build errors.
- User: listening and touchscreen usability decisions. Their approval governs practical release milestones; distinguish listening approval from numerical firmware equivalence.

## Release sequence
Preserve approved source pins and binaries. Windows collection with 25 selected slots first; expand to 50 after listening/UI feedback. Reuse the same native definition/variation registry and host-independent page model for Force. Build Force after Windows editor/selection usability is established; keep standalone hardware-approved packages. Codex gets one compact actionable build handoff with exact branch, commit, options, target, asset roots, check expectations. Do not delay musical testing for exhaustive desktop research. Native compiler and short safety/metadata checks are useful; avoid long mandatory validation gates.

## UI contract
- Reference canvas 800x480, dark high-contrast panel, large readable names/values, effect and variation selectors at top, global Mix and Bypass, active/load status and page navigation. Only selected algorithm controls in custom editor; host parameter IDs remain stable ROM-specific, never reuse one ID for different algorithms.
- One registry provides labels, units, ranges, defaults, variation lists and native stable IDs. One collection manifest defines available ROMs and order for both host and asset generator. Page capacity 12 (4x3). Do not hand-author a second mapping list per platform.
- Prefer original discrete choices when established: ROM28-30 LP cutoff uses ten legal settings. No invented intermediate values. Display units and choice labels should be evidence-based; other specialized formatting can improve incrementally. Do not add cosmetic meters or unsupported controls.
- Windows renderer is native HWND/GDI; Force must use its native UI integration, not port Windows graphics. Adapt same metadata to touch, page layout and eventually Q-Link assignment. Defer Q-Links until core editing and switching work.
- GUI refresh and file loading stay off audio thread. Keep one active DSP and at most one staged/retired DSP. Preserve short switching fade, per-ROM parameter banks and separate versioned state identities. Do not imply that mapped variation recall reproduces hidden firmware states.

## Current approved baseline
Hall V0.2.1, source 8f57c76, listening approval fd23c36, branch chatgpt/fx-unit-hall-v021. User liked custom editor V0.2; Hall decay correction passed listening. Three Hall compatibility files match approved source exactly in next 25-slot branch. Installed binaries remain untouched. 25-slot source selected from current 669-mapping all-50 registry, 330 selected native controls and 39 pages. Other algorithms and full host automation/project restore not blanket approved. Exact factory routing, rotor/VCF/cabinet firmware state and detector coefficients remain research gaps; only request focused local extraction when it blocks an audible improvement.

## Full-name custom editor policy (V0.3 listening feedback)
- Custom VST and Force editors use descriptive, unabbreviated parameter labels. Original LCD mnemonics remain internal aliases for research and stable mapping lookup; do not rename stable parameter IDs or break saved sessions. Host-facing names may also be expanded where compatible.
- Group by signal-processing function before pagination. Keep Phaser Center, Rate, Width, Feedback and Depth together; likewise Flanger controls. Keep reverb controls together. Use a responsive layout or wrapping rather than truncation; retain a readable touch layout on Force.
- Audit every selected ROM against the original musician's manual, firmware field inventory, editor registry and actual DSP write path. Record missing, duplicated, inactive and misrouted controls separately; visibility alone is not functional verification. Do not fabricate mappings to fill gaps.
- V0.3 feedback: ROM07 Phase Depth reportedly missing, Phase Rate separated from other phaser controls; ROM07/08 modulation response and reverb low-frequency decay require investigation. Verify BUS1 modulation+reverb, BUS2 reverb-only and BUS3 dry against original routing and the stereo insert adaptation. Preserve the listening-approved Hall correction unchanged.
- Next release should prioritize these corrections and full descriptive names across the 25-slot collection before expansion to 50. Source changes, compilation and listening approval are distinct milestones.

## Review rule
Update this workflow and each release handoff when user feedback changes decisions. Record source, build and listening evidence separately; do not call a source candidate compiled, installed, or approved without evidence. Keep any provisional behavior explicit. No background work promised.
