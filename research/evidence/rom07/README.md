# ROM-07 PHASER+REVERB evidence

Variation 1 PHASE RATE is recovered across all documented values 0–99. Selector 0x0B calls 0xFFF97A4E, reads the 100-word table at 0xFFF856D6, and writes the zero-extended word to GPR 0x8E. The full ordered table is in `coefficient-calculations.json`.

Variations 2–4 operation-stream destinations, initialization, routing and program identity have not been checked. Other controls remain point-mapped or unresolved. See `source-index.json` and `MASTER_INDEX.json`.

Existing one-step transaction evidence, when available, is in `control-transactions.json`. These are observed points with event-correlation caveats, not full-range mappings.
