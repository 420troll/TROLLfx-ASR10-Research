# ASR-10 — Next targeted firmware extraction

Continue the existing all-50 research assignment without restarting. Read numerical research on research/chatgpt-numerical-families: 0990e9e (refined midrange interpolation), ddeafd7 (full EQ Q validation), e60cfd7 (EQ and guitar filter families), 2b1e2ae (shared dynamics). The 18-setting EQ Q table is complete; do not repeat extraction.

1. Original EQ interpolation tables: use existing MID FC selector-09 captures, preferably 700 or 6000 Hz. Identify actual table, nodes, width, stride, signedness, integer rounding and legal endpoints. Compare to 41 candidate nodes in 0990e9e. Extend to bass and treble.
2. Guitar ROM28–30: extract original low-pass coefficients with all eight ordered writes per setting. Recover high-pass frequency index conversion and coefficient tables.
3. Detector routing ROM43–48: identify physical serial inputs, ordinary audio and detector/key paths, prioritizing ROM44 KEYED EXPNDR and ROM47 DUCKER.
4. Research ahead: Batch 05 ROM09,26,37,38,39,40,41; shared modulation, pitch, oscillator-rate and delay calculations.

Publish compact numerical evidence incrementally to research/all-rom-firmware-evidence. Do not repeat completed extraction, modify production code or wait for listening tests. ChatGPT handles mathematical analysis and implementation.

## Production checkpoint

65a6b08 integrates shared dynamics timing, 35 ratio choices, and coupled expander threshold encoders. Independently checked 70/70 published observations. Ratio domains and endpoints remain provisional; ROM43/44 ratio destinations and key routing remain unknown. fe5e44a integrates refined 41-node mid EQ candidate (26/34 exact, maximum error 1 LSB before overriding observed anchors). Original interpolation instructions remain unverified. Full EQ Q table integrated at 6768b0c. These are shared source handlers, not compiled plugins. Preserve approved versions and continue individual Batch 04 definitions and build integration.
