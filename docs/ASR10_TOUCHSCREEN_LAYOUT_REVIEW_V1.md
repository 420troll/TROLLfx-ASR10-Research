# ASR-10 touchscreen-first layout

The editor keeps two static pages and uses the SDK's native touch controls. MAIN provides FX Slot, Wet / Dry, Input Gain, Output Gain, and touch-only Host Bypass. EFFECT provides HALL DECAY bound directly to stable VST parameter 29 only when FX Slot 1 is selected. EDIT BANK and EDIT SLOT 1–8 widgets use the SDK-supported `visibleWhen` conditions driven by non-automatable availability parameters 55–63, so unmapped controls have no visible knobs. HALL slot3/index48 is hidden because it mirrors index29 and rejects duplicate writes; slot4/index49 remains the verified two-choice HFD 31/32 route. ROOM exposes slots1–3. The bank selector appears only when the selected effect has multiple banks.

The SDK generator requires `Q-Links.json` and automatically assigns hardware Qs to parameter widgets based on their grid cells; the schema has no per-control touch-only switch. The release pipeline therefore retains the required file but writes all Screen Mode and Program Mode assignments as `-1`. Touchscreen widgets continue to call their exact VST host parameter indices through the SDK.

The public 64-parameter list and saved chunks are unchanged. Dynamic edit-bank parameters 46–54 and availability flags 55–63 retain their IDs/state. Availability flags gate presentation only; they do not modify actual routing. Hall slot3 is hidden to avoid the index48 decay alias, while slot4/index49 retains the independently tested HFD route. No DSP mapping changed. Screen and Program Mode Q-Link assignments remain -1.

## Generated skin evidence

The pinned SDK base is `4521c247a2deae30efb9e93d53fc8f9390c51e81`. With the host-sim parameter dump SHA256 `d842a8e014bb48e7a88c2c5fa281b9e2f6775ff2328b2bd9306a2cdbd26c5517` and `ui.json` SHA256 `71bee2fb4131ea1bca63c46b4e5c3d8ef6339997d22755504798646f86d278f9`, the generator emitted a two-page skin with fifteen direct host-parameter widgets. After `compact_skin.py` and assigning every Screen Mode and Program Mode Q-Link to `-1`, the final hashes are:

- TUI: `606c77c7ef3d01b85c3b360b284b4588f32b38517387d213a15962d094394e7e`
- Q-Links: `227a7a8cff63e0a1bc11b80acd784b52104f81c631c855fc96348e6db193d60a`

The generated 1280×628 layout report has no warnings or errors for HALL and ROOM. The previews show the fixed pages and the selected-effect visibility:

| Page | Touchscreen-first preview |
|---|---|
| MAIN | ![Touchscreen-first MAIN](force_simulator/screenshots/touchscreen-first-main.png) |
| EFFECT / HALL | ![Touchscreen-first EFFECT for HALL](force_simulator/screenshots/touchscreen-first-effect.png) |
| EFFECT / ROOM | ![Touchscreen-first EFFECT for ROOM](force_simulator/screenshots/touchscreen-first-room-effect.png) |

Two clean disposable SDK-generation runs used the same params/ui/SDK inputs: `/tmp/asr10-touchscreen-first-gen-final2/Plugin Skins` and `/tmp/asr10-touchscreen-first-gen-repeat/Plugin Skins`. Their final TUI and Q-Links were byte-identical (the hashes above). The new previews are generated from those final files with HALL and ROOM sample visibility states; physical Force rendering and touch gestures remain unverified.

## Queue behavior

The focused diagnostic `/tmp/asr10-v11-rapid-edit-queue-diagnostic.py` exercises VST2 callbacks independently of Q-Link data. After startup, the 0→99 request queued 290 remaining GPR events (58 complete five-register raw groups) after its first group. Pending count fell by five per processed frame and reached zero after 58 more frames. A new 0 target during that pending path was accepted after generation 1 applied; its 490 remaining events drained over 98 frames. The trace contained 158 complete ordered groups total, exactly matching both original OS step paths, with no duplicate index-48 mirror writes. Generation 2 applied raw 0/display 0; 10,000 more frames produced no writes or queue growth. This work leaves the callback and DSP queue unchanged, so touchscreen-only presentation does not reduce that expected HALL transition workload.

## Focused validation

`force_plugin/tools/test_catalog.py` checks the two pages, fifteen direct widget bindings, 64-parameter runtime sources, and all Screen Mode and Program Mode Q-Links unassigned. `tools.force_simulator.tests.test_skin_layout` checks touch hit zones, direct index-29 binding, conditional bank/slot visibility for HALL and ROOM, no visible unsupported knobs, page geometry, clipping, and idempotent skin profiling. Production host tests cover the 0–99 index-29 path, raw write groups and generations, audio values, and the index-48 mirror.
