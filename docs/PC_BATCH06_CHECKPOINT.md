# PC Batch 06 — production checkpoint

Parent: Batch 05 source handoff 351aa81. Source and listening approval are separate. Preserve all prior plugins. User requested continuing production ahead of listening tests.

Six target slots: ROM11 CMP+DIST+REV, ROM12 DIST+CHO+REV, ROM13 WAH+DIST+REV, ROM27 VCF+DISTORT, ROM31 SPKR CABINET, ROM32 TUNABLE SPKR.

Evidence audit 9070002: 160 transaction records reviewed, 124 distinct isolated observations across six ROMs. Counts by ROM: 21,34,21,24,2,22. Use research/evidence/CHATGPT_PC_BATCH06_ISOLATED_AUDIT.json. Research baseline 496c0dc. Existing shared EQ tables, gain, nonlinear gain, dynamics, timing and modulation helpers are available from Batch 04/05. Encoder capacity eight (3ad2ebd). Reuse only confirmed bindings and bounded candidates; ROM31 currently only output gain isolated, investigate larger coefficient groups and cabinet selection rather than inventing mappings. Review ROM11 threshold raw/display discrepancy, distortion filter coefficient families and ROM32 mid3 register bindings. Implement individual mappings, variations, identities, build target and handoff. No compile/install or complete Batch 06 definitions yet. Research ChatGPT continues pitch/rotor and filter tasks separately; do not wait for listening before developing new source.

All-50 source accounting: 37 slots have source candidates after Batch05; Batch06 adds six when implemented, Batch07 seven. Earlier 20 + Batch04 ten + Batch05 seven = 37. No automatic background work implied.
