# Two targeted completion probes — December 1, 2026 Pacific

Local research Codex only: reuse existing ASR-10 OS 3.53 boot environment. No builds, installs, broad sweeps or production changes.

## 1. ROM02 — 44KHZ REVERB
Select ROM02, enumerate all factory variations, capture exact LCD names and each variation's complete LCD page cycle. Record observed count, firmware identity and capture provenance. Publish to research/evidence/rom02/variations.json on research/all-rom-firmware-evidence. Existing file has zero observed variations. Do not substitute ROM01 names or infer hidden state from LCD pages.

## 2. Shared sine table
Use existing CLI --dump-table or --hexdump support (inspect actual CLI syntax). Read 44 BE16 words, indices 84..127, inclusive byte range 0xFB5DAE..0xFB5E05 (88 bytes). Record address, raw index, word, firmware identity and provenance. Compare independently against round(32767*sin(pi*i/254)); retain any mismatches. Publish a small evidence JSON on research/all-rom-firmware-evidence. Do not export firmware or raw full dumps. The existing numerical evidence is research/evidence/CHATGPT_SHARED_PAN_MIX_SINE_TABLE.json at the December 1 checkpoint. Do not count inferred values as direct observations.

Stop after these two probes and report commit SHA, observed variation count/names and table comparison count. No other research requested.
