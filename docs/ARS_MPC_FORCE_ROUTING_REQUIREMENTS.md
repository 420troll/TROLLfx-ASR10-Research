# ARS MPC — Binding routing requirements for Force/MPC and future builds

User decision, 2026-12-05. This supersedes earlier design proposals and handoff language that treats global Wet/Dry as a required feature. Do not carry forward legacy controls or signal paths merely because they exist in the Windows implementation.

## Required architecture

- Host stereo input feeds BUS1, BUS2 and BUS3 independently, without automatic division.
- BUS1/BUS2 are processed sends; BUS3 is the dry path, controlled by Dry Level.
- Preserve original algorithm-specific routing, mixing, feedback, factory gain and output summing.
- Output is the three-bus architecture's output sum. No additional dry branch around the buses, no post-sum global Wet/Dry crossfade, and no global input gain slider.
- Standard host bypass is separate from internal mixing. Preserve intrinsic DSP modulation and original algorithm-specific mix controls.

## Implementation and migration

Applies to all 50 algorithms, Windows and Force/MPC ports. Audit the existing `kMix` parameter, its DSP path, defaults, automation, UI and serialized state; do not simply hide the knob. Preserve legacy state parsing and stable IDs where needed, but do not let legacy global mix values recreate an external dry path. Document any unavoidable migration behavior explicitly. Do not silently alter the pinned Windows V1 candidate; make changes in a separately identified, tested revision.

## Acceptance gates

- Verify that BUS1/BUS2/BUS3 at zero produce no input feedthrough (allow existing tails to decay).
- Verify BUS3 alone yields the intended dry signal, and isolated BUS1/BUS2 follow their algorithm routes.
- Verify no parallel host-input branch contributes to active processing output outside the three buses.
- Verify all 50 slots, factory variations, automation and state migration, including old sessions with non-default global mix values.
- Force touchscreen Mix & Routing page groups BUS1, BUS2, Dry Level and original algorithm-specific mix controls. No global Wet/Dry widget.

This is a binding product design decision, not an invitation to reopen closed firmware research. The existing source and binary are not asserted to comply until audited and tested.
