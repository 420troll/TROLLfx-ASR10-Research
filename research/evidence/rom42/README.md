# ROM-42 EQ+COMPRESSOR evidence

Variation 1 COMP RATIO has 35 observed choices. The display order indexes the selector-09 table at 0xFFFB5972 and writes GPR 0x8B. All 35 output words and inverse-matched indices are in `coefficient-calculations.json`; only selected indices were directly traced through A6. The lookup, not a general division formula, is required.

Variation-specific initialization, routing, and complete program identity comparisons remain open. Other parameters are partial or unresolved. See `source-index.json` and `MASTER_INDEX.json`.

Existing one-step transaction evidence, when available, is in `control-transactions.json`. These are observed points with event-correlation caveats, not full-range mappings.
