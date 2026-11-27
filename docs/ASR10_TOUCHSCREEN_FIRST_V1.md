# ASR-10 touchscreen-first editor contract

This V1.1 UI presents controls that can be operated directly on the Force touchscreen. The host parameter itself is authoritative:

| Page | Visible controls | VST indices |
|---|---|---|
| MAIN | FX Slot, Wet / Dry, Host Bypass, Input Gain, Output Gain | 0, 1, 4, 2, 3 |
| EFFECT | HALL DECAY, EDIT BANK, EDIT SLOT 1–8 | 29, 54, 46–53 |

The heading and HALL range text are informational. Bypass remains a touch switch. All eight existing EDIT SLOT controls remain touch-accessible, including EDIT SLOT 4 at index49; the effect-bank selector remains at index54.

The MPC SDK requires a `Q-Links.json`; `gen_ui.py` binds parameter widgets to hardware Qs by grid location and exposes no touch-only schema flag. The package builder therefore retains the required JSON structure and assigns `-1` to every Screen Mode and Program Mode Q-Link. The screen controls remain bound to their exact VST parameters.

The plugin's public parameter ABI remains 64 entries, with all IDs, order, saved chunks, and legacy meanings unchanged. Parameters 46–53 and 54 retain their existing identities, ordering, runtime, saved-state behavior, and automation meaning. They are touchscreen controls only; the hardware map is fully unassigned. On HALL, index48 is a read-only mirror of index29 and does not create a second DSP route; its legacy bank behavior remains available on supported effects.

No DSP changes are included. Focused validation covers generated package structure, direct index-29 VST callbacks, generation-matched ordered writes, HALL audio at low/mid/high values, the index-48 mirror, state restoration, and queue stabilization. The physical Force renderer and touch interaction have not been tested in this task.
