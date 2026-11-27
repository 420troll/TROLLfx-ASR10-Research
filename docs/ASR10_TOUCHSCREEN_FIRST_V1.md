# ASR-10 touchscreen-first editor contract

This V1.1 UI presents controls that can be operated directly on the Force touchscreen. The host parameter itself is authoritative:

| Page | Visible controls | VST indices |
|---|---|---|
| MAIN | FX Slot, Wet / Dry, Host Bypass, Input Gain, Output Gain | 0, 1, 4, 2, 3 |
| EFFECT | HALL DECAY, EDIT BANK, EDIT SLOT 1–8 | 29, 54, 46–53 |

The heading and HALL range text are informational. Bypass remains a touch switch. The EFFECT page uses SDK `visibleWhen` conditions tied to existing non-automatable availability flags. Hall decay appears only for FX Slot 1. Dynamic EDIT SLOT controls appear only when the selected effect/bank has a verified route; the bank selector appears only when multiple banks exist. On HALL, slot 3/index48 is hidden because it mirrors direct decay index29 and rejects writes; slot 4/index49 remains the verified HFD 31/32 touch route. On ROOM, slots 1–3 appear. Unsupported slots have no visible knob.

The MPC SDK requires a `Q-Links.json`; `gen_ui.py` binds parameter widgets to hardware Qs by grid location and exposes no touch-only schema flag. The package builder therefore retains the required JSON structure and assigns `-1` to every Screen Mode and Program Mode Q-Link. The screen controls remain bound to their exact VST parameters.

The plugin's public parameter ABI remains 64 entries, with all IDs, order, saved chunks, and legacy meanings unchanged. Parameters 46–54 retain their existing identities, ordering, runtime, saved-state behavior, and automation meaning. Existing availability booleans 55–63 gate only screen visibility; they remain non-automatable and do not change DSP support. On HALL, the slot3 availability flag is false to avoid showing the non-writable index48 mirror of index29. Hardware Q-Link maps remain fully unassigned.

## FX Slot selection

FX Slot is a 50-choice host parameter: normalized values `0/49` through `49/49` map to catalog slots 1–50. The touch skin uses the SDK generic slider with its long-choice `menu` overlay. The wide-screen postprocessor must preserve the SDK `Show Overlay: menu overlay` actions. The prior compactor replaced those actions with a knob overlay, leaving the generated skin without the 50-choice menu action. The current generated component remains a menu slider bound to VST index0; the VST callback, provider, and runtime still load the selected package asynchronously.

Focused native VST coverage selects every one of the 50 catalog indices and waits for that package to reach `READY`. This verifies the host-parameter-to-runtime path for the local validated package set. Physical Force touch interaction remains unverified until a new candidate is independently accepted and exercised on-device.

No DSP changes are included. Focused validation covers generated package structure, direct index-29 VST callbacks, generation-matched ordered writes, HALL audio at low/mid/high values, the index-48 mirror, state restoration, and queue stabilization. The physical Force renderer and touch interaction have not been tested in this task.
