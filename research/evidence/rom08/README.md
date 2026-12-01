# ROM-08 FLANGER+REVERB evidence

Variation 1 FLANGE RATE is recovered across all documented values 0–99. Selector 0x0B calls 0xFFF97A4E, reads the 100-word table at 0xFFF856D6, and writes each zero-extended word in order to GPRs 0x85 then 0x84. The full table is in `coefficient-calculations.json`.

Variations 2–4 operation-stream destinations, initialization, routing and program identity have not been checked. Other controls remain point-mapped or unresolved. See `source-index.json` and `MASTER_INDEX.json`.

Existing one-step transaction evidence, when available, is in `control-transactions.json`. These are observed points with event-correlation caveats, not full-range mappings.
