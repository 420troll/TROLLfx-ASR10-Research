# TROLLfx ASR-10 development workflow — standing project instructions

Established 2026-12-01 by the user and ChatGPT. Apply in future ASR-10 conversations and across the related research, reference-engine, Akai Force and Windows VST3 projects unless the user explicitly changes direction.

## Ownership

- **ChatGPT leads:** inspect connected repositories and published evidence directly; derive and test numerical calculations; cross-compare firmware handlers, coefficient tables and register bindings; design the shared production architecture; write, review and publish source code and validation tools; decide the next efficient experiment. Do the work directly rather than delegating it to Codex when ChatGPT has the necessary access and tools.
- **One consolidated research Codex is the local laboratory:** access local proprietary firmware, private captures and emulator instrumentation unavailable to ChatGPT; execute targeted probes; extract raw parameter operands, operation descriptors, table addresses, arithmetic intermediates, ordered register writes, variation initialization and isolated routing evidence; publish compact numerical results incrementally. Reuse existing local captures and known working headless tooling.
- **Codex also compiles and installs when needed:** local Windows VST3 and Akai Force builds, packaging and installation. Run additional agents only for genuinely distinct necessary work, not duplicate research or reasoning.
- **User tests:** listening, practical parameter range and behavior, variation recall, host usability, routing and performance on actual equipment. User approval is distinct from numerical evidence.

## Operating rules

1. Consult existing research and approved source before requesting new local experiments. Read GitHub evidence directly rather than asking the user to paste reports already accessible there.
2. Use one active consolidated firmware research agent for all 50 effects. Keep the duplicate dedicated ROM-35 session paused; preserve its findings and branches. Do not restart redundant research without a concrete need.
3. Research reusable calculation families first. Verify effect-specific inputs, raw/display conversions, destinations, signedness, rounding, coupling, sample-rate and variation dependencies; shared selector identity alone is not proof of an identical mapping.
4. Ask Codex only for information or actions inaccessible to ChatGPT. Specify the exact missing values and targeted probes; do not request repackaging of already published observations. Avoid repeated all-50 discovery, lengthy UI sweeps, unnecessary audio recording for arithmetic probes, index churn, redundant documentation, and new DSP/framework rewrites.
5. Publish actionable results early, with provenance and confidence. Separate observed points, inferred formulas, full-domain evidence, verified routing, implementation and user approval. Keep proprietary firmware binaries and private raw captures local.
6. Maintain the hardware-first production policy: reuse the shared ES5510 production engine, keep implementations minimal, preserve working versions and rollback points, prioritize full usable parameter ranges and audible testing. Provisional mappings may be used when clearly identified and bounded safely; incomplete research certification must not impose artificial exact-point restrictions or block practical releases. Defer unnecessary UI polish and Q-Link work.
7. Keep research and production parallel. ChatGPT should consume available evidence, do calculations and implementation directly, then give Codex precise build/install or local evidence requests. Do not wait for complete coverage of all 50 effects.
8. Use separate branches for ChatGPT's independent changes when a Codex agent is working concurrently. Never overwrite approved releases or ongoing research indiscriminately. Report actual commits, what was tested, and what remains unverified.
9. At every handoff, ask: Can ChatGPT do this directly? If yes, do it. If not, request only the minimal local evidence or execution needed from Codex. Do not revert to the old workflow of repeatedly writing broad Codex prompts for work ChatGPT can perform.

## Reference locations at establishment

- Consolidated evidence branch: `research/all-rom-firmware-evidence`.
- Independent analysis branch: `chatgpt/rom35-numerical-audit-1321f9a`.
- Preserved dedicated branch: `chatgpt/rom35-v01`, pinned handoff source `1fe8973`.
- Independent audit: `research/evidence/rom35/CHATGPT_NUMERICAL_AUDIT.json` (674eef7).
- Signed feedback family audit: `research/evidence/rom35/CHATGPT_FEEDBACK_FAMILY_AUDIT.json` (31553fa).
- Dedicated research handoff: `research/evidence/rom35/CHATGPT_DEDICATED_BRANCH_HANDOFF.json` (5800491).

These are starting references, not assertions that those commits remain latest. Check current branch heads when resuming.

**Default workflow: ChatGPT does the research analysis and development; Codex obtains inaccessible local numerical evidence and compiles/installs; the user tests.**
