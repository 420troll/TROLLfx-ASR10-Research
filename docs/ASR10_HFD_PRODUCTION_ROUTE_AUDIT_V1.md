# HFD production route audit

> Historical UI mapping snapshot. The touchscreen-first V1 contract in
> [ASR10_TOUCHSCREEN_FIRST_V1.md](ASR10_TOUCHSCREEN_FIRST_V1.md) supersedes its
> former fixed-Q index-49 assignment. The current EFFECT page conditionally
> shows the verified dynamic slot4/index49 touchscreen control only when the
> availability flag is on; all hardware Q-Links are unassigned. HFD IDs, state,
> and runtime behavior remain unchanged.

## Verified host route

The existing HFD contract is VST2 parameter index 30, ID
`factory_v4_slot1_hi_freq_damping`, host name `HI FREQ DAMPING @ 01`, with
two choices represented by normalized values 0 and 1. A focused production
VST2 test uses ordinary `effSetParameter` calls at index 30, then checks the
write generation and applied generation before accepting the output.

For the HALL program, the two choices produce these ordered, same-frame GPR
pairs:

| Existing choice | GPR `0x6c` | GPR `0x6d` |
|---:|---:|---:|
| 31 | `0x57ffff` | `0x280000` |
| 32 | `0x56ffff` | `0x290000` |

The focused test also saves and reloads each choice through the regular VST2
chunk path, checks the same target pair after restore, renders audio for both
choices, and requires a measurable A/B difference. A separate idle instance
is the no-edit control: after startup, no HFD GPR writes or new HFD generation
are allowed, and output must remain finite and non-silent.

After applying choice 31, the test also processes another 128 frames without
an edit and verifies the generation is unchanged and no repeat HFD GPR pair is
emitted.

## Full-range compatibility limit

The independent raw sweep shows HFD supports display values 0–99. Its source
report is
`/home/gamer/research/private-results/asr10-hfd-sweep-20261126/range-scan/slot-01-hi-freq-damping-report.json`
(SHA256 `b4b92126eeff29f78eb673578be801b226b518bbb8d839104ae323e155f1ac18`).
The supplied direct GPR replay summary is
`/home/gamer/research/private-results/asr10-hfd-sweep-20261126/captured-gpr-replay-01/summary.json`
(SHA256 `e9f1b25a771a3c9396090cafe1b545d6c1bf9ab3e2aa9a847eac06f45741a688`).
That replay is explicitly a direct OS-boundary replay, not proof of the
production VST runtime. It supplies the paired endpoint values used by the
focused production test above; no sweep or native replay was repeated here.

The public parameter identities and their historical meanings cannot safely
carry the full 0–99 range. Index 30 is the existing two-choice automation
parameter. `EDIT SLOT 4`, index 49, is also an existing normalized two-choice
route for HFD in this program; changing its scale would alter old automation
semantics. VST2 `effSetParameter` contains no saved-chunk version context, so
the chunk migration hook cannot distinguish old automation from new values.
The SDK exposes declared host parameters, chunk extra state, and custom value
formatting; its generated UI controls bind to host parameter handles. It has
no private editor interaction/state channel that could carry HFD's raw value
without changing the host contract.

Therefore the existing parameters retain their two-choice meaning. This does
not claim a production HFD 0–99 host control. The static EFFECT page exposes
the existing HALL HFD route through `EDIT SLOT 4` at index49, so only its
verified 31/32 points are editable; the existing index-29 HALL DECAY control
remains the full-range control. Other HFD raw states remain supported by the
underlying raw-state work but are not exposed through a compatible production
host interface.

The next registered HALL control, REVERB MIX BUS1 at index 27, is a distinct
two-choice parameter with verified writes for 28/29. The checked-in registry
does not mark it `AUDIO_VERIFIED`, so it cannot replace HFD as an independently
verified audio control. Reusing index 27 for HFD would also change that
parameter's identity and meaning. The existing index-29 DECAY control is
therefore retained as the next compatible full-range control; no unrelated
parameter is repurposed or newly exposed.

## Static skin refresh

The source UI remains exactly two static pages and has no conditional
visibility. MAIN places its heading, FX Slot selector and selected effect
status, Wet/Dry, touch bypass, and gains in the first two rows. EFFECT keeps the direct HALL
DECAY knob and fixed `HALL DECAY 0-99` label. It also shows the generic
`EDIT SLOT 4` readout. It contains only Name/Value labels, no knob artwork,
actions, or touch hit zone; the SDK value text reports the currently mapped
label, its exact supported point list, and current value. With HALL selected it
displays `HI FREQ DAMPING 31/32:31` or `HI FREQ DAMPING 31/32:32`. A selected
effect with no verified slot 4 route displays `NO VERIFIED CONTROL`; the VST2
set callback rejects edits until a verified route is selected.

Q-Link assignments stay fixed: MAIN `[0, 1, 2, 3, -1…]`; EFFECT Q1→29,
Q4→49, and Q2/Q3/Q5–Q16 unassigned. The Q-Link map does not change when FX
Slot or EDIT BANK changes.

The SDK's generated generic value labels do not append parameter units by
themselves. The plug-in's supported `formatValue()` hook now formats Wet/Dry
as `100%` and the gain controls as `0.0 dB`; a binary-bound VST test checks
these exact display strings. The generated MAIN preview confirms the values
fit their standard widget labels. HALL DECAY uses its discrete 0–99 display,
and EDIT SLOT 4 displays its verified enumerated point list and current value in a static readout.

Pinned-SDK `gen_ui.py` output is kept in a disposable directory. The SDK's
pre-profile `TUI.json` SHA256 is
`504b4bd9a09e61becbeb25fc193cd7e12d3324b31897bd5eea320183d8302d3b`.
`compact_skin.py` then widens the FX Slot fader's status value and applies the
static EDIT SLOT 4 readout profile. The final post-profile `TUI.json` SHA256 is
`15bb2709eeaac46f5aff63430d5555d39e15f1f65f10694932311f6eaf62be12`.
The SDK-emitted Q-Link map is unchanged by that profile and has SHA256
`d3ba66f9a515048e7a85930450fd68d230c56272356ef4d57eeb0b4e3cf0ade5`.
`test_catalog.py` checks the hashes of the actual supplied generated files as
well as their page, map, component and route contents. The readout is
noninteractive; Q4 remains a fixed host assignment to index49.
- [MAIN generated preview](force_simulator/screenshots/asr10-bank-access-main-generated.png), SHA256 `728aa7a39be044322c12963bbf41cce641e240270cf30ea918d3c8ca94c8a7a7`
- [EFFECT generated preview](force_simulator/screenshots/asr10-bank-access-effect-generated.png), SHA256 `50d455bd14692db729e82244e1335dd8601fd0426708fb80ac93170e3262087f`

The previews are Pillow renderings of generated SDK JSON and PNG assets, not
captures from Force firmware. The selected FX name/status, HALL DECAY text,
and dynamic EDIT SLOT 4 range/value fit without clipping or overlap. The FX
selector's fader filmstrip is shown; its menu overlay is present in generated
TUI. Physical Force touch/encoder handling remains unverified.

## Focused validation

Run from the isolated development worktree with the SDK overlay and local
factory assets:

```sh
AKAI_FORCE_SDK=/tmp/trollfx-asr10-sdk-overlay-91z7ttk7 \
TROLLFX_FACTORY_PACKAGES_DIR=/home/gamer/asr10-force-assets-v1 \
TROLLFX_HALL_DECAY_NATIVE_GATE=1 \
python3 -m unittest tools.force_simulator.tests.test_native_integration.NativePluginIntegration.test_vst2_hfd_existing_31_32_points_production_route_audio_and_chunk
```

Result: `Ran 1 test ... OK`. The test confirms all 64 parameter IDs remain in
the saved state and that index 30 retains its existing ID. SDK UI generation,
the exact Q-Link checks, Python compilation, and `git diff --check` also pass.
