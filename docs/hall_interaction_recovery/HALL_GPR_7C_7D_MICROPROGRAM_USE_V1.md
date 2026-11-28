# HALL GPR 0x7C / 0x7D microprogram use

This is a static, decoded-instruction cross-reference for the recovered 89-word HALL Variation 1 program. It extends the consumer data in `HALL_GPR_PIPELINE_CROSS_REFERENCE_V1.json` and is linked to the bounded OS-side analysis in `HFD_02_0A_ASSOCIATION_REVIEW_V1.json`. The machine-readable companion records hashes for the local decoded listing and full PC02 schedule audit; neither proprietary instruction words nor firmware assets are copied here.

| GPR | PC | Decoded MAC operation | Directly visible use |
| --- | --- | --- | --- |
| `0x7D` | `0x01` | `g7d × SER0R → +DOL` | Scales the SER0 right lane in a MAC whose destination includes DOL. |
| `0x7D` | `0x08` | `g7d × SER0L → +DOL` | Scales the SER0 left lane in a MAC whose destination includes DOL. |
| `0x7C` | `0x04` | `g7c × SER0R → +DOL` | Scales the SER0 right lane in a MAC whose destination includes DOL. |
| `0x7C` | `0x0C` | `g7c × SER0L → +DOL` | Scales the SER0 left lane in a MAC whose destination includes DOL. |

The two GPRs therefore participate in the decoded SER0-to-DOL signal path, each on both left and right serial lanes. That supports a low-level description as coefficient-weighted input contributions to DOL. Calling them an input mix, dry path, wet/dry balance, gain, or another musical control would go beyond the available evidence: the user-facing identity of SER0 and the coefficients’ musical purpose have not been established.

The candidate HFD pair `0x6C`/`0x6D` has a different topology in this same program: `0x6C` multiplies DIL at PCs `0x28` and `0x55`; `0x6D` multiplies `g64`/`g61` at PCs `0x29` and `0x56`. This structural difference does not prove the HFD label, but it is consistent with keeping the 0x7C/0x7D setup writes separate from the HFD coefficient claim. The matched no-edit OS trace independently records 0x7C/0x7D setup commits before the edit page is opened; see the linked HFD association review.

## Limits

- The listing establishes operand and destination topology, not why the OS writes these values.
- The delay-RAM operation present in those slots and the instruction pipeline are not evidence that 0x7C/0x7D are HFD coefficients.
- No audio perturbation was run, and no new emulator or hardware capture was made.
- No claim is made about production plugin mapping or original audible semantics.

Private evidence paths and SHA-256 values are in the JSON companion. The local decoded listing SHA-256 is `569ff6c8f77e9ec5695bf64d956c7d86a6bb67339b3dbeec79bea2c12f0ef374`; the full schedule timing audit SHA-256 is `4204da5792fa1b0865ce316da14bb94c36d455eb86e4fd354f365b69c95675d7`.
