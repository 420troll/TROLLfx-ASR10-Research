# Factory Program Batch Build — 2026-11-30

## Result

- 50/50 factory-program plugin packages built; 0 failures.
- Elapsed build time: 1166.52 seconds.
- Native, ARM32 and ARM64 outputs were produced for each slot.
- The Akai SDK reported successful package validation for the generated targets.
- Package checksum inventories were independently recomputed for all 50 candidate directories. Each inventory matched `SHA256SUMS`; each ARM32 binary hash matched both its release manifest and the external build report.
- SDK commit: `4521c247a2deae30efb9e93d53fc8f9390c51e81`.
- SDK compatibility-header SHA-256: `d77aaf02e97d1e25ca852e4577c22f1a3edbae06d7c597fcb3c69ea296e27492`.
- Source base: `c95aa15ee0256264053f95c772e3ac81fa191a3a`; the build manifest also binds the then-current generated inputs, including the uncommitted name-length fix by `source_inputs_sha256`.
- Installation was not performed.

The long VST product-name issue was corrected by generating the compact
`ASR10 NN <factory name>` form. All names fit the SDK's 31-byte limit and match
the packaged metadata. Two clean generations from the same provider index and
registry were byte-identical across 252 generated files.

The generated package exposes host Mix only. The separate Linux native runtime
smoke passed for all 50 factory packages, with finite non-silent wet output and
a wet/dry difference. It is a shared-runtime test, not per-candidate ARM binary
audio evidence. Candidate binary audio and physical Force behavior remain
untested.

## Artifact handling

The detailed build report, validated factory package index and candidate
directories remain local because they contain private package identities and
paths. No factory payload or per-slot proprietary evidence is committed here.
The candidate folders are preserved and were not modified by this checkpoint.

The build was completed before the generated wrapper's SDK `reset()` lifecycle
fix. The wrapper now restores the prepared factory checkpoint through the
controller's allocation-free reset path. Consequently, the 50 earlier
candidates are historical outputs, not current-source candidates; they remain
unchanged and can be compared or rolled back locally. The builder now supports
slot selection, live progress, resumable reports and exact candidate checksum
validation. A new package pass should be produced from the corrected generator
before hardware use.
