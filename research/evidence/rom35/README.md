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


## Variation and rate update

The four 20-field internal display arrays have been imported from the all-ROM consolidated array already present in `include/trollfx/rom35_variation_defaults.hpp` at the synchronized `47c6fd9` baseline. `variations.json` and the inventory mark these as display defaults; they do not establish raw parameter state, recall initialization, modulation fields for variations 2–4, shared program/memory identity or routing. A separate saved rate probe confirms FLANGERATE 31→32 writes GPR 0x90 from `0x000145` to `0x00015D` identically twice. This is a finite difference only; the full rate curve remains unknown.


## WIDTH / FLANGE CENTER observations

Existing VAR1 traces show exact ordered register writes for WIDTH 4→5 and FLANGE CENTER 1→2 in the coefficient file. WIDTH touches GPR 0x8D, 0x6A and 0x6B; CENTER leaves 0x8D unchanged and touches 0x6A/0x6B. In both traces 0x6A and 0x6B move by +0x1000. The reverse transitions do not restore every pre-edit value, so the records do not establish a full-range formula; peer coupling or stateful update behavior remains unresolved.


## Serial and delay-memory snapshot findings

The private ES5510 snapshot contains an 89-word ROM-35 program and host serial control `0x48`. Decoding the serial operands shows reads from SER0, SER2 and SER3 channel pairs, then writes to SER1 L/R; the host control enables SER1 output. This establishes DSP port direction/use, not the physical BUS1/BUS2 assignment. The same runtime snapshot reports `memsiz=0xFF`, `memmask=0xFFFF00`, `memincrement=0x100`, `memshift=8`, and a 1,048,576-word emulator DRAM mask. These are checkpoint configuration values, not the ASR hardware capacity or proof of combined delay/echo allocation limits. Details are in `routing.json` and `dsp-register-usage.json`.
