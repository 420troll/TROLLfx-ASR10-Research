# Latest status — 2026-12-02 Pacific

Read README.md, WINDOWS_VST_CROSS_REPOSITORY_INTAKE.md and MODULATION_DIFFERENTIAL_PREPARATION.md first for established numerical evidence and original handler bindings.

## Current pinned branches
- Production experimental 10: chatgpt/pc-experimental10-v1 at ae8e3162712a10437f23ca87aafb2b79f70191e2. Local Codex reports 10/10 Release x64 builds and timeout-bounded factory enumeration, ten distinct IDs, installed 70 bundles total (60 previous retained). Not full host validation.
- Diagnostic toolkit: chatgpt/ar-dsp-lab-v01 at 6207409a280914ebac55267f47b003b5e95c75e6. tools/ar_dsp_lab.py and docs/AR_DSP_LAB_V01.md. Offline GPR monitor, oscillator statistics and instruction trace comparison implemented; native traces and renderer connections pending.
- Numerical research: research/chatgpt-numerical-families at 4e091916fc4a3a0de963129bfa1180faf5a01547.
- Local evidence: research/all-rom-firmware-evidence at a5a8de750e629891a751fb0380a5122e5819765d.
- Canonical checkpoint before this update: 49f73ef7ac557ec56f42061b52f016fcc78a63e3.

## Batch10 listening report (user)
Pass ROM01 Hall, ROM26 EQ Delay LFO, ROM39 pitch. Issues ROM07 phaser audible but wrong; ROM08 flanger audible but wrong; ROM09 reverb okay, motion strange, initialization similar to 07/08; ROM35 closer flanger but questionable; ROM37 ringing pulses near modulation extremes. ROM38/40 untested. 3 pass, 5 issues, 2 untested. No blanket algorithm accuracy certification. Standalone Batch10 has no custom editor; remaining issues cannot be attributed solely to consolidated UI.

## Latest research Codex progress (user-relayed, awaiting committed raw evidence)
ROM07 Center write isolated at GPR8C; accompanying GPR86 changes reported as one-time 64-step feedback ramp following edit, not repeated center writes. Recover endpoints, per-step arithmetic, actual cadence, triggering conditions and DSP consumption; do not assume this explains sustained ringing. ROM08 Center six ordered values including unchanged Width reaffirmed; ROM37 Width79 raw 65 -> 67 at 80 -> 66 at 79 reaffirmed. Fresh no-edit intervals and checkpoint hashes underway. Treat ramp as reported finding, not verified production law until evidence arrives. No new commits at local-evidence or diagnostic branch tips at time of status check.

## Next production decisions
User prefers factory routing, remove diagnostic input slider; next names display prefix *AR, physical filename AR (Windows forbids *). Preserve installed builds. Investigate initialization overwrites independently; compare untouched factory state against editable controller, same clock/routing/program. No arbitrary feedback clamps or invented modulation oscillators. Prioritize ROM07/08/35/37; ROM09 requires original rotary CPU processing. No new production changes in this checkpoint.

## Roles
Research Codex: local original firmware extraction. Diagnostic Codex: validate AR DSP Lab, trace dynamic oscillator registers, establish A/B renderer adapters. ChatGPT: inspect source, numerical derivation, integration and release preparation. Build Codex: local compilation and installation. User: listening approval. No further broad research duplication.
