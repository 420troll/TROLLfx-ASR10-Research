# ROM-35 EQ+FLNGR+DDL firmware evidence

Derived evidence for the Windows VST3 implementation review. The export uses existing local live-editor and emulator captures; proprietary package data, audio, raw logs, ROMs, firmware, and memory dumps remain local.

## Recovered from existing captures

- 28 independently editable LCD fields across 28 effect pages, plus the VAR selector. Compound LCD pages are split into separate fields in `parameter-inventory.json`.
- VAR 1 (`PAN A FLANGE`) LCD defaults for all 28 fields, including BUS1/BUS2 mix and external MOD SRC/DST/MIN/MAX setup.
- 44 correlated one-step up/down transactions for 22 controls (all partial; zero full-range mappings). Six other fields have no correlated transaction in the capture. The transaction export identifies observed selector, handler, committed GPR value changes and DSP consumer where present.
- One independent flange-rate 31→32→31 probe confirms a baseline-differenced GPR 0x90 change from 0x000145 to 0x00015d and exact reverse restoration.
- Slot 35 program identity/run-boundary summary: 89 active words, 29,761.895 Hz, frame 2,578,411; historical load/audio render succeeded.

## Still unresolved

- Full-range firmware coefficient calculations, arithmetic constants/tables, endpoint/interior examples, directional differences and coupled-control behavior. A one-step value is not a full-range mapping.
- Defaults and ordered initialization for variations 2–4; whether those variations change program, routing or memory layout. Only VAR 1 was captured live.
- Physical input/output serial routing, processing order, internal summing and delay RAM/feedback organization.
- Exact DSP operand relationships beyond transaction-level observed GPR consumers.

See `source-index.json` for local evidence provenance and `coefficient-calculations.json` for the specific required next probes. All paths there are local to the capture machine; the derived JSON is self-contained for the facts it claims, but unresolved items require additional local firmware captures.


## Accelerated recovery update (mined delay evidence)

The preserved partial delay sweep and direct analogue probe establish the ROM-35 DLY TIME L mapping to GPR 0x34 at 0, 1, 2, 300, 586, 1113 and 1500 ms. Every point matches `((30 * ms + 8 + 1) << 8) & 0xffffff`; the endpoints map to `0x000900` and `0xAFD100`. The partial sweep stopped at 586 ms and is not being repeated. Existing one-step transactions independently confirm the +1 ms delta and four destinations for DLY L/R and ECHO L/R. Physical RAM capacity and combined four-channel allocation limits remain unresolved; the evidence reports programmed offset addresses only. See `coefficient-calculations.json` for captured values and provenance.
