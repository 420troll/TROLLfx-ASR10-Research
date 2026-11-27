# ASR-10 touchscreen layout review

This review reflows the generated 1280×628 editor while retaining the two static pages and their existing host parameter bindings. It uses the pinned MPC SDK generator at base commit `4521c247a2deae30efb9e93d53fc8f9390c51e81`, then applies the repository's generated-skin profile.

## Changes

- MAIN places FX Slot and Wet / Dry in large horizontal fader panels across the first row. Input Gain, touch-only Host Bypass, and Output Gain occupy the second row as larger controls.
- EFFECT gives `DECAY TIME @ 01` a 598×160 parameter widget with a 410 px name field. The knob and its SDK actions remain intact, and it remains bound to parameter 29. The fixed `HALL DECAY 0-99` text stays informational. EDIT SLOT 4 remains a touch-inert readout bound to parameter 49.
- Both pages use the upper 530 px of the 628 px surface for controls. The layout has no out-of-bounds items, clipped labels, or overlapping labels in the generated-skin layout report.
- The page count and fixed Q-Link assignments are unchanged: MAIN Q1–Q4 map to `[0,1,2,3]`; EFFECT Q1 maps to 29 and Q4 maps to 49; all other Q-Links are unassigned.

The custom component profiles clone SDK-supported knob, fader, and toggle definitions and change only their component bounds and label positions. No parameter identity, order, or DSP code changed. Hardware scaling and touch behavior for the larger bounds still need a device check.

## Generated artifacts

The pinned SDK generated the pre-profile skin from the current `ui.json` and the SDK host-sim parameter dump. The generated output was then passed through `tools/force_simulator/compact_skin.py` and the existing locked Q-Link assignment step in `build_release.py`.

- Final TUI SHA256: `7c067be5363a3df39e2427f94882553682abb05b9bdad49a5989df147dd98ee9`
- Q-Links SHA256: `d3ba66f9a515048e7a85930450fd68d230c56272356ef4d57eeb0b4e3cf0ade5`
- Machine-readable layout report: [ASR10_TOUCHSCREEN_LAYOUT_REPORT_V1.json](force_simulator/ASR10_TOUCHSCREEN_LAYOUT_REPORT_V1.json)

The current-source regeneration was repeated twice with the pinned SDK base commit `4521c247a2deae30efb9e93d53fc8f9390c51e81`, the same SDK parameter dump (`d842a8e014bb48e7a88c2c5fa281b9e2f6775ff2328b2bd9306a2cdbd26c5517`) and the same `ui.json` (`d4b41cbf1119014546f84e990fb83ab263232c55f983e11b9d63aabdafb54ba1`). Both final outputs were byte-identical. The TUI hash is now `b7cb76907c23bad478fbbf745d6f09ebe3bc22381c295034f5dbdbbadc69b392`; the Q-Link hash remains unchanged. The TUI difference from the earlier reviewed hash is limited to generated replacement strings reflecting current plugin value formatting and selector status text. The page geometry, parameter bindings, and locked Q-Link map remain unchanged; generated-skin structure checks and layout tests pass.

Before and after previews use the same sample values and the repository's Pillow renderer. Knob and fader film strips are scaled to the generated component bounds in these previews.

| Page | Before | After |
|---|---|---|
| MAIN | ![Before MAIN layout](force_simulator/screenshots/asr10-layout-before-main.png) | ![After MAIN layout](force_simulator/screenshots/asr10-layout-after-main.png) |
| EFFECT | ![Before EFFECT layout](force_simulator/screenshots/asr10-layout-before-effect.png) | ![After EFFECT layout](force_simulator/screenshots/asr10-layout-after-effect.png) |

## Focused validation

Using the pinned SDK generated directory as `TROLLFX_GENERATED_SKIN_DIR`:

```sh
python3 force_plugin/tools/test_catalog.py
python3 -m unittest tools.force_simulator.tests.test_skin_layout -v
```

Both commands passed. The catalog test confirms exactly two generated pages, all seven widget bindings, the fixed Q-Link maps, and the HALL control's widened name area. The layout tests report no overlap, clipping, or bounds errors.
