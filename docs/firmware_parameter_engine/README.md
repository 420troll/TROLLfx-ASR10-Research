# Original OS handler fingerprints

`EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json` consolidates existing ROM-01 HALL and ROM-03 ROOM dispatcher evidence. It groups exact shared ROM entry points and the `FFF97998` coefficient emitter, records the full 14-operation ROOM DECAY refresh pass, and separates directly observed handlers from descriptor/table-only candidates. The ROOM pass is not interpreted as saying every dispatched operation was caused by the selected DECAY edit.

The strongest reusable Pass A lead is the shared `FFF97998` three-output arithmetic emitter called from both selector-03 decay and selector-06 diffusion handlers. Its caller inputs, call/return PCs, destination order, existing HALL/ROOM value checks, and observed D3 upper-word precondition are recorded in the machine index. Selector 0A also shares entry `FFF97A2C` across HFD and bandwidth descriptors, but the operands select different output GPR pairs and its helper routines are outside the available OS payload.

Only ROM-01 HALL and ROM-03 ROOM currently have parameter dispatcher traces in this index. The 50-slot effect summaries are DSP program/register snapshots, not OS parameter-handler traces. Do not extrapolate these handler groups to the other factory effects without an edit-correlated descriptor, CPU dispatch and ordered host-write capture.

Validate with:

```sh
python3 -m jsonschema -i docs/firmware_parameter_engine/EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json docs/firmware_parameter_engine/existing_handler_fingerprint_groups.schema.json
python3 -m unittest tests/parameter_controls/test_existing_handler_fingerprint_groups.py
```
