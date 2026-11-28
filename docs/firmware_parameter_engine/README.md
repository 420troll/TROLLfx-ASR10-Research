# Original OS handler fingerprints

`EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json` consolidates existing ROM-01 HALL and ROM-03 ROOM dispatcher evidence. It groups exact shared ROM entry points and the `FFF97998` coefficient emitter, records the full 14-operation ROOM DECAY refresh pass, and separates directly observed handlers from descriptor/table-only candidates. The ROOM pass is not interpreted as saying every dispatched operation was caused by the selected DECAY edit.

The strongest reusable Pass A lead is the shared `FFF97998` three-output arithmetic emitter called from both selector-03 decay and selector-06 diffusion handlers. Its caller inputs, call/return PCs, destination order, existing HALL/ROOM value checks, and observed D3 upper-word precondition are recorded in the machine index. Selector 0A also shares entry `FFF97A2C` across HFD and bandwidth descriptors, but the operands select different output GPR pairs and its helper routines are outside the available OS payload.

The focused `EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json` retains code-level HALL/ROOM analysis. The new `PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json` indexes the 50-slot automated discovery dataset: 1,612 bounded edit transactions, 2,303 observed dispatches, 4,161 ordered host GPR requests and 316 exact invocation fingerprints across 26 selectors. These are transaction-window invocation groupings, not unique formulas or proof that every write was caused by the single selected field; static instruction-level arithmetic remains established only for the analyzed HALL/ROOM routines. Slot 1 HALL remains represented by its existing pre-collated compact capture.

Validate both indexes with:

```sh
python3 -m jsonschema -i docs/firmware_parameter_engine/EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json docs/firmware_parameter_engine/existing_handler_fingerprint_groups.schema.json
python3 -m jsonschema -i docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json docs/firmware_parameter_engine/pass_a_all50_handler_fingerprint_index.schema.json
python3 -m unittest tests.parameter_controls.test_existing_handler_fingerprint_groups tests.parameter_controls.test_pass_a_all50_handler_fingerprint_index
```

`SELECTOR_COVERAGE_TRIAGE_ALL50_V1.json` ranks the observed selectors by unique effect labels, field-name reach and transaction evidence volume. The ranking is a work-prioritization aid only: the source is windowed, some selectors are display/state operations with no observed host write, and reach does not prove a shared formula or causal write attribution. Rebuild it reproducibly with:

```sh
python3 tools/original_os_reference/rank_selector_coverage.py \
  docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json \
  docs/firmware_parameter_engine/SELECTOR_COVERAGE_TRIAGE_ALL50_V1.json
python3 -m unittest tests.parameter_controls.test_selector_coverage_triage
```

An executable reference for the statically reconstructed `FFF97998` arithmetic emitter is available at `tools/original_os_reference/recovered_calculations.py`. It returns the three observed 24-bit output payloads in order; callers supply operation-stream destinations separately. Its fixture tests compare it with the HALL/ROOM captures already recorded in `EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json`. It does not infer coefficient meaning or claim applicability outside captured HALL/ROOM call paths.

The all-50 index was generated from the private dataset at `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/factory-parameter-discovery-v1.json` (SHA-256 `30e09a6773d6b5fef9969db63f96e8c1c3e4aae2b7e793938a519637d6e55484`). Raw traces and ROM/firmware payloads remain private.

The focused HALL handler follow-up is in `HALL_SELECTOR_07_0B_0C_ROUTINE_STATUS_V1.json`. Selector 07's `FFF979CC` body establishes one formula-driven GPR01 write; the separately correlated HALL GPR08 write remains unattributed. Selector 0B/0C target and GPR identities are retained as observations because their handler bodies are not listed in the existing disassembly. Validate with:

```sh
python3 -m jsonschema -i docs/firmware_parameter_engine/HALL_SELECTOR_07_0B_0C_ROUTINE_STATUS_V1.json docs/firmware_parameter_engine/hall_selector_07_0b_0c_routine_status.schema.json
python3 -m unittest tests.parameter_controls.test_hall_selector_07_0b_0c_routine_status
```
