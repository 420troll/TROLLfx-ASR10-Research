# ROM12 variation-3 and ROM17 decay evidence status — 2026-12-04

## ROM12 variation 3, relocated callback 0x02A76A

The existing original-OS callback trace establishes the following arithmetic outcome: D2 is `0x0038FFF7` at PC `0x02A7BA`; arithmetic shift right by two produces `0x000E3FFD` at `0x02A7BC`; the callback helper writes GPR `0x85=0x0E3FFD`. Entry is `0x02A76A`, return `0x00781C`, descriptor A5 `0x0002A7FC`, A4 `0x00001488`. See [`variation-3-target-discrepancy-2026-12-04.json`](../research/evidence/rom12/variation-3-target-discrepancy-2026-12-04.json) and the captured manifest [`ROM-12-V3.json`](../research/evidence/callback-operands-2026-12-03/ROM-12-V3.json).

This does not satisfy the requested instruction-word/full-register reconstruction. The private callback log SHA-256 is `82246a4ac51225dbe21d201d5f2a1d269cf2155e0196e59eaf9ebda9bd19c02c`; its per-PC records include D0–D4 plus A1/A4/A5, not instruction words or all D/A registers. The A4-indexed word observed at PC `0x02A77C` is zero. The candidate `2*0xD7FF*0x20 + 0x030000` yields `0x38FFC0`, which misses the live `0x38FFF7` by `0x37`. Do not assign that candidate to the live source operand or infer the relocated routine from the ROM-resident variation-1 handler.

A targeted callback code-memory capture at `0x02A76A–0x02A7BC` with all D0–D7/A0–A7 at each instruction boundary is still required. Existing log evidence should not be described as a full register trace.

## ROM17 decay table pointer

Existing reversible editor observations confirm only the display transition `0.71→0.73→0.71` and ordered GPR `0x6E: 0x1B0000→0x1C0000→0x1B0000`, with the DSP first use at ROM17 PC `0x05`. The exact decay table/data pointer, index operand, and callback arithmetic remain unobserved. See [`coefficient-calculations.json`](../research/evidence/rom17/coefficient-calculations.json), [`source-index.json`](../research/evidence/rom17/source-index.json), and [`control-transactions.json`](../research/evidence/rom17/control-transactions.json).

No pointer is inferred from the handler PC `0xFFF9787C` or two discrete display points. A targeted original-OS instruction/data-read trace of the ROM17 DECAY TIME handler is required to resolve it.
