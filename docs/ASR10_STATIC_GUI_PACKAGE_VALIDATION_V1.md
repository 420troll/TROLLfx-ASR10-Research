# Static GUI package validation V1

Status: focused SDK-generated skin validation only. No candidate was built or
installed.

## Generated package contract

The catalog test now validates the generated package skin against the fixed UI
contract before checking widget geometry:

- `TUI.json` has exactly `MAIN` and `EFFECT`; `Q-Links.json` has exactly two
  corresponding Screen Mode maps.
- MAIN Q1–Q4 map to `[0, 1, 2, 3]`; Q5–Q16 are unassigned. EFFECT Q1 maps to
  index29 DECAY TIME and Q4 to index49 EDIT SLOT 4; every other Q-Link is
  unassigned.
- The generated top-level widgets and parameter bindings must match the
  allowlist. MAIN binds only FX Slot0, Wet/Dry1, Input Gain2, Output Gain3,
  and touch-only Host Bypass4. EFFECT binds only DECAY TIME29 and EDIT SLOT4
  index49. No extra page, stale BROWSE/EDIT/MIX page, or other host parameter
  widget is accepted.
- No generated top-level control may carry conditional invalidation handles.

Index49 is the fixed, route-gated dynamic bank. When the selected effect has
no verified EDIT SLOT4 route, the plugin reports `NO VERIFIED CONTROL` and
rejects parameter changes without queuing DSP writes. The native VST test
checks this behavior.

The static TUI still renders index49 with knob artwork on effects without a
verified route. A live simulator layout pass shows that the `NO VERIFIED
CONTROL` value fits without clipping, but the knob remains visually present.
The inspected SDK supports static text and interactive widgets, but no
per-selection read-only/disabled widget state under the fixed-page/no-dynamic
map constraint. Thus the test proves that unsupported edits are rejected; it
does not prove the widget looks noneditable. If visual noneditability is a
release requirement, use a static explanatory text widget instead of the
touchscreen knob and leave Q4's fixed host map as a separate decision. Physical
Force touch and encoder rendering remain unverified.

## Evidence

The pinned SDK skin at
`/tmp/trollfx-bank-access-ui-rAz40z/Plugin Skins` has exactly the required
pages and maps:

- `TUI.json` SHA256 `504b4bd9a09e61becbeb25fc193cd7e12d3324b31897bd5eea320183d8302d3b`
- `Q-Links.json` SHA256 `d3ba66f9a515048e7a85930450fd68d230c56272356ef4d57eeb0b4e3cf0ade5`

Focused checks from the GUI worktree:

```sh
TROLLFX_GENERATED_SKIN_DIR='/tmp/trollfx-bank-access-ui-rAz40z/Plugin Skins' \
python3 force_plugin/tools/test_catalog.py

AKAI_FORCE_SDK=/tmp/trollfx-asr10-sdk-overlay-91z7ttk7 \
TROLLFX_FACTORY_PACKAGES_DIR=/home/gamer/asr10-force-assets-v1 \
TROLLFX_HALL_DECAY_NATIVE_GATE=1 \
python3 -m unittest \
  tools.force_simulator.tests.test_native_integration.NativePluginIntegration.test_vst2_unmapped_edit_slot4_is_display_only_and_rejects_changes -v
```

Results: generated package contract passed; 50 effect labels, 594 catalog
descriptors, and 19 verified runtime routes passed. The native unverified-route
test passed with local 50/50 package validation. A native-value simulator pass
for HALL and slot10 reported no layout errors or text-clipping warnings on
either page; slot10's EDIT SLOT4 value was `NO VERIFIED CONTROL`, with the
static knob still visible. Python compilation and `git diff --check` passed.
