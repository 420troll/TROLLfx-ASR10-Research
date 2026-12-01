# ROM-35 EQ+FLNGR+DDL firmware evidence

This export consolidates existing OS 3.53 editor and transaction captures. It contains derived numeric findings only; raw logs, captures, ROMs, firmware, program images, and factory assets remain local.

## Recovered

- 29 controls: VAR plus 28 separately editable LCD fields. Exact displayed labels and defaults for all four variations are in `parameter-inventory.json` and `variations.json`.
- The four variation names are PAN A FLANGE, KEYS FLANGE, PSYCHO FLANGE, and SAMPLE AND HOLD. External modulation assignments are recorded separately from internal L/R LFO and sample/hold controls.
- 44 one-step up/down transaction observations cover 22 numeric controls. `control-transactions.json` records selector, handler target, ordered committed GPR groups, and matching DSP first-use records when observed. Its event-window correlation caveat is retained.
- Flange rate 31→32→31 restores GPR 0x90 from 0x000145→0x00015d→0x000145; the committed value is observed at DSP PC 0x1E as `mac_right`.
- Bass frequency 500→501→500 updates GPRs 0x57 and 0x58 by −1638/+1638 in this ROM. Related EQ effects share the selector/handler family, while their numeric deltas differ.
- Program/run boundary: 89 active words, 29,761.895 Hz, frame 2,578,411, and 140 scheduled firmware events. These are historical emulator results, not tests of a production plugin.

## Unresolved

- Full-range raw conversions, arithmetic constants and lookup tables; endpoint/interior values; direction/history behavior; coupled-control laws.
- Variation-specific raw defaults, program identity, ordered initialization, routing and whether all variations can share one ES5510 instance.
- Physical input/output serial routing, isolated bus behavior, internal summing and complete delay-memory/feedback paths.
- Complete DSP operand and register-consumer decode beyond the captured transaction points.

See `source-index.json` for provenance and concrete local sources. `coefficient-calculations.json`, `parameter-mappings.json`, and `control-transactions.json` contain numeric evidence and explicit limits.


## Targeted flange-rate sweep

A current-source emulator capture selected ROM-35, variation 1, traversed the displayed FLANGERATE domain 0–99 in both directions, and restored the starting value 31. Per-value display and matched GPR 0x90 writes, where present, are in `coefficient-calculations.json` under `full_range_sweep`. The handler PC was 0xfff97792. Some display transitions had no separately matched write in the bounded event window, so the sweep does not claim a complete coefficient table or formula. This is variation-specific evidence. Raw captures remain private.
