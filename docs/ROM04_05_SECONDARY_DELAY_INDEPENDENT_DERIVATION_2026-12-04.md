# Independent secondary delay derivation
Source: df37f0297b9aae5f030d1655983764d12afdc2aa, research/evidence/rom04 and rom05 control-transactions.json, coefficient-calculations.json, variations.json. Table B from V0.4 b71cc1aebc2a5e43a95baf19dfae5949f80d4062.
Both BUS2 left AND right reversible transactions exist; label R disambiguated by BS2 panel prefix. ROM04 selector07 slope30, ROM05 selector18 slope44. From all four observed time points per ROM, shared addends are 60001 (EA61) and 57201 (DF71) respectively, using handler formula (ms*slope+addend+1)<<8. Derived, not directly observed descriptor operands. Left GPR0F right GPR10. Eight distinct anchors match, including both sides. Endpoints below are predicted, not runtime verified.
| ROM | ms | GPR word |
|---|---:|---|
| 4 | 0 | EA6200 |
| 4 | 50 | F03E00 |
| 4 | 51 | F05C00 |
| 4 | 60 | F16A00 |
| 4 | 61 | F18800 |
| 4 | 150 | FBF600 |
| 5 | 0 | DF7200 |
| 5 | 50 | E80A00 |
| 5 | 51 | E83600 |
| 5 | 60 | E9C200 |
| 5 | 61 | E9EE00 |
| 5 | 150 | F93A00 |
BUS2 mix raw30/31 -> GPR7A 320000/338000; GPR7B 7FFF00 both. Candidate reuse Table B raw and complement, matching both points; selector0E differs from BUS1 selector02, so verify lookup descriptor/full range. Feedback raw32/33 -> GPR07 DFDFE0/DEDEDF; selector19 neg24(raw*010101) matches. Preserve raw alias history, do not claim unique display conversion.
All eight LCD variation rows: secondary mix23, feedback25, L50, R60 except VAR2 R150. No exact hidden-state claim.
Next: use these formulas as a compact candidate; verify actual descriptor addend, lookup table pointer and extreme edits before production. No need to repeat adjacent probes. ROM37 wider audio replay remains local; ROM12 relocated routine and ROM17 table pointer still require missing runtime captures. Do not modify frozen V0.4.
