# TROLLfx Retro ASR UI Kit V1
User selected Retro ASR on 2026-12-05. This design is the default for ARS MPC hardware skins. Base release source 1354adcdf7803ec58ee1fe6909a27b6470a036d6. UI-only branch; no DSP changes.
 
Palette: base #1b1d19, panel #282b24, control #35392f, accent #b7df89, text #e4edda, muted #929d87. Native Roboto or Titillium Web. Use high contrast, clear numerical values and descriptive parameter labels. No input slider or global wet/dry blend. Preserve effect-native bus labels and controls; do not label BUS3 dry when routing does not establish that. Group modulation, delay, reverb, EQ and mixer controls; keep rate/width/feedback together. Use native menu overlays for effect and variation choices; defer Q-Link assignment.
 
Generate graphics using the official MIT SDK renderer (reviewed tools/make_ui_kit.py blob 3270302f1ecfed4a7b64272723f1fdc722a48410):
 
    python3 force_plugin/tools/make_retro_asr_kit.py --sdk /path/to/AkaiForceSDK --out /tmp/retro-asr
 
The script overrides palette in memory, writes all official-size filmstrips and button graphics plus kit.json and preview.png, then checks PNG dimensions. No SDK files modified. Retain SDK MIT notice in distributed assets. First version recolours existing geometry; custom tick marks and recessed face geometry from the conceptual mockup are future artwork refinements, not implemented by this generator. Not executed or hardware-tested here.
 
Native UI integration: use generated assets in hand-written skins or configure stock generator with custom accent for initial test. The SDK generator may overwrite asset names; verify final packaged image hashes, parameter bindings, 1280x628 content bounds and max 32 tabs. Conditional visibility per effect needs native validation. No static 50-effect page explosion. Do not use a browser-based UI inside Force.
 
Reference: https://github.com/inmusic-software/mpc-plugin-builder-sdk/tree/main/ui-kit
