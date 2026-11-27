# ASR-10 touchscreen-first layout

The editor keeps two static pages and uses the SDK's native touch controls. MAIN provides FX Slot, Wet / Dry, Input Gain, Output Gain, and touch-only Host Bypass. EFFECT provides HALL DECAY bound directly to stable VST parameter 29, the EDIT BANK selector at index54, and all eight touch EDIT SLOT controls at indices46–53. EDIT SLOT 4 / index49 remains visible and touch-accessible. The HALL EDIT SLOT 3 mirror at index48 remains non-writable for HALL and does not duplicate the direct index29 DSP route.

The SDK generator requires `Q-Links.json` and automatically assigns hardware Qs to parameter widgets based on their grid cells; the schema has no per-control touch-only switch. The release pipeline therefore retains the required file but writes all Screen Mode and Program Mode assignments as `-1`. Touchscreen widgets continue to call their exact VST host parameter indices through the SDK.

The public 64-parameter list and saved chunks are unchanged. The dynamic edit-bank parameters 46–54 and their routing code remain in the plugin for existing host state and automation. They retain touch widgets and have no Q-Link assignment in this touchscreen skin. No DSP code changed. The HALL route still uses the ordinary index-29 callback, so removing Q-Link assignments does not shorten its OS-derived write path.

## Generated skin evidence

The pinned SDK base is `4521c247a2deae30efb9e93d53fc8f9390c51e81`. With the host-sim parameter dump SHA256 `d842a8e014bb48e7a88c2c5fa281b9e2f6775ff2328b2bd9306a2cdbd26c5517` and `ui.json` SHA256 `b4b4e90c9de5ba51233649b325eaf1151c90e2b8d19132bf60a3a9a6140538cc`, the generator emitted a two-page skin with fifteen direct host-parameter widgets. After `compact_skin.py` and assigning every Screen Mode and Program Mode Q-Link to `-1`, the final hashes are:

- TUI: `ae7e47c65d5b9e7d52d7b11b6d2fbc807f7e6c0233efb58437c89393b1f15870`
- Q-Links: `227a7a8cff63e0a1bc11b80acd784b52104f81c631c855fc96348e6db193d60a`

The generated 1280×628 layout report has no warnings or errors. The after previews show both static pages:

| Page | Touchscreen-first preview |
|---|---|
| MAIN | ![Touchscreen-first MAIN](force_simulator/screenshots/touchscreen-first-main.png) |
| EFFECT | ![Touchscreen-first EFFECT](force_simulator/screenshots/touchscreen-first-effect.png) |

The previous layout previews remain as historical evidence. The new previews are generated from the final SDK TUI and Q-Link files with sample values; physical Force rendering and touch gestures remain unverified.

## Queue behavior

The focused diagnostic `/tmp/asr10-v11-rapid-edit-queue-diagnostic.py` exercises VST2 callbacks independently of Q-Link data. After startup, the 0→99 request queued 290 remaining GPR events (58 complete five-register raw groups) after its first group. Pending count fell by five per processed frame and reached zero after 58 more frames. A new 0 target during that pending path was accepted after generation 1 applied; its 490 remaining events drained over 98 frames. The trace contained 158 complete ordered groups total, exactly matching both original OS step paths, with no duplicate index-48 mirror writes. Generation 2 applied raw 0/display 0; 10,000 more frames produced no writes or queue growth. This work leaves the callback and DSP queue unchanged, so touchscreen-only presentation does not reduce that expected HALL transition workload.

## Focused validation

`force_plugin/tools/test_catalog.py` checks the two pages, fifteen direct widget bindings, 64-parameter runtime sources, and all Screen Mode and Program Mode Q-Links unassigned. `tools.force_simulator.tests.test_skin_layout` checks touch hit zones, direct index-29 binding, EDIT BANK, all eight EDIT SLOT widgets including index49, page geometry, clipping, and idempotent skin profiling. Production host tests cover the 0–99 index-29 path, raw write groups and generations, audio values, and the index-48 mirror.
