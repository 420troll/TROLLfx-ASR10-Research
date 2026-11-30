# Factory Program Batch Build — 2026-11-30

## Result

- 50/50 factory-program plugin packages built twice; both runs had 0 failures.
- Initial batch elapsed 1166.52 seconds. The corrected-source batch elapsed 1165.52 seconds.
- Native, ARM32 and ARM64 outputs were produced for each slot.
- The Akai SDK reported successful package validation for the generated targets.
- Package checksum inventories were independently recomputed for all 50 candidate directories. Each inventory matched `SHA256SUMS`; each ARM32 binary hash matched both its release manifest and the external build report.
- SDK commit: `4521c247a2deae30efb9e93d53fc8f9390c51e81`.
- SDK compatibility-header SHA-256: `d77aaf02e97d1e25ca852e4577c22f1a3edbae06d7c597fcb3c69ea296e27492`.
- Initial source base: `c95aa15ee0256264053f95c772e3ac81fa191a3a`, with a source-input fingerprint for the then-current generator.
- Corrected-source commit: `565bf068f8406b9595423f3bd3bf39cd60a3973e`.
- Installation was not performed.

The long VST product-name issue was corrected by generating the compact
`ASR10 NN <factory name>` form. All names fit the SDK's 31-byte limit and match
the packaged metadata. Two clean generations from the same provider index and
registry were byte-identical across 252 generated files.

The corrected-source batch was regenerated twice from the same provider index
and registry; all 252 generated files were byte-identical. The generated
packages expose host Mix only. The separate Linux native runtime smoke passed
for all 50 factory packages, with finite non-silent wet output and a wet/dry
difference. That is a shared-runtime test, not per-candidate ARM binary audio
evidence. The current candidate manifests correctly mark candidate audio and
physical Force behavior `NOT_RUN`.

## Artifact handling

The detailed build report, validated factory package index and candidate
directories remain local because they contain private package identities and
paths. No factory payload or per-slot proprietary evidence is committed here.
The candidate folders are preserved and were not modified by this checkpoint.

The first 50 candidates, made before the generated wrapper's SDK `reset()`
lifecycle fix, remain unchanged and available for rollback/comparison. The
second 50-package set is current to the corrected source commit. Its manifests
bind source and SDK commits, slot/program identity, ARM32 and ARM64 hashes,
package checksum inventory, and experimental `playable:false` metadata. The
builder supports slot selection, live progress, resumable reports and exact
candidate checksum validation. No packages were installed.
