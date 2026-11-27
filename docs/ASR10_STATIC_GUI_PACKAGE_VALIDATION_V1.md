> Historical GUI validation snapshot. The current touchscreen-first contract
> is in [ASR10_TOUCHSCREEN_FIRST_V1.md](ASR10_TOUCHSCREEN_FIRST_V1.md); it uses
> SDK availability flags to gate dynamic controls and leaves every hardware
> Q-Link unassigned.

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

Index49 is a fixed, route-gated dynamic bank displayed as a noninteractive
Name/Value readout. The generated local component has only Label children,
empty actions, and `ignoreMousePresses: true`; it has no knob artwork or touch
hit zone. The Q4 host map still binds index49, so HALL's verified 31/32 HFD
route remains available through Q4. With an effect that has no verified
EDIT SLOT4 route, the readout shows `NO VERIFIED CONTROL` and the VST callback
rejects changes without queuing DSP writes. The native route test verifies
that guard. The SDK schema supports `ignoreMousePresses` on the component
definition; physical Force touch and Q-Link behavior remain unverified.

## Evidence

The pinned SDK skin has exactly the required pages and maps. The hashes below
distinguish SDK generator output from the final postprocessed skin:

- Pre-profile SDK `TUI.json`: `504b4bd9a09e61becbeb25fc193cd7e12d3324b31897bd5eea320183d8302d3b`
- Final post-profile `TUI.json`: `15bb2709eeaac46f5aff63430d5555d39e15f1f65f10694932311f6eaf62be12`
- `Q-Links.json` (unchanged by the profile): `d3ba66f9a515048e7a85930450fd68d230c56272356ef4d57eeb0b4e3cf0ade5`

`test_catalog.py` binds the generated package checks to the exact final TUI
and Q-Link SHA256 values, then checks page names, Q-Link maps, host bindings,
and readout component structure.

Focused checks from the GUI worktree:

```sh
SDK_SKIN='/tmp/trollfx-bank-access-ui-rAz40z/Plugin Skins'
FINAL_SKIN_ROOT="$(mktemp -d /tmp/trollfx-final-skin-check.XXXXXX)"
cp -a "$SDK_SKIN" "$FINAL_SKIN_ROOT/"
FINAL_SKIN="$FINAL_SKIN_ROOT/Plugin Skins"
python3 tools/force_simulator/compact_skin.py "$FINAL_SKIN/TUI.json"
TROLLFX_GENERATED_SKIN_DIR="$FINAL_SKIN" python3 force_plugin/tools/test_catalog.py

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
either page; slot10 displayed `NO VERIFIED CONTROL` in the readout and had no
touch hit zone for index49. Python compilation and `git diff --check` passed.
