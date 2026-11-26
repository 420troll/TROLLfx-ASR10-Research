# HFD production route audit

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

Therefore this change preserves both existing parameters and their two-choice
meaning. It does not claim a production HFD 0–99 host control or expose one in
the Force skin. The existing index-29 HALL DECAY control remains the only
full-range control on the EFFECT page. Other HFD raw states remain supported
by the underlying verified raw-state work, but have not been wired through a
compatible production host interface.

The next registered HALL control, REVERB MIX BUS1 at index 27, is a distinct
two-choice parameter with verified writes for 28/29. The checked-in registry
does not mark it `AUDIO_VERIFIED`, so it cannot replace HFD as an independently
verified audio control. Reusing index 27 for HFD would also change that
parameter's identity and meaning. The existing index-29 DECAY control is
therefore retained as the next compatible full-range control; no unrelated
parameter is repurposed or newly exposed.

## Static skin refresh

The source UI remains exactly two static pages and has no conditional
visibility. MAIN now places its heading and FX Slot label, FX selector,
Wet/Dry, touch bypass, and gains in the first two rows. EFFECT is clearly
HALL-specific and places the existing HALL DECAY knob and fixed `HALL DECAY
0-99` label beside its heading. The Q-Link assignments remain MAIN
`[0, 1, 2, 3, -1…]` and EFFECT `[29, -1…]`.

Pinned-SDK `gen_ui.py` output was generated in the disposable directory
`/tmp/trollfx-hfd-static-ui-6unGeQ/Plugin Skins`; the SDK-emitted Q-Link map
was then set to the locked map and checked by `test_catalog.py`.

- `TUI.json` SHA256: `a23e760705791ed85638f096ea5d29cc8805f8715be2a36ec8356a69f02d523e`
- `Q-Links.json` SHA256: `9968bd48e43f392d498d5feef8e504a1dcad301e4c4912389a80138beacaf09d`
- [MAIN generated preview](force_simulator/screenshots/asr10-static-main-generated.png), SHA256 `33d5aaa167ce7f3d0eef9d3eca987fa71e2f1c7fdcaa67739b2262bc9bb12bc5`
- [EFFECT generated preview](force_simulator/screenshots/asr10-static-effect-generated.png), SHA256 `26da6c755f0a13cc08ac5bb2d9d3020ff2cffe0f676b39428b65ec63dc2d9c6f`

The preview is a Pillow rendering of the generated SDK JSON and PNG assets,
not a capture from Force firmware. It records one known clipping issue: the
SDK's fixed knob component truncates the registered label `DECAY TIME @ 01`
within its 156-pixel name field. The adjacent static HALL DECAY label remains
readable. The FX selector uses the SDK slider, whose artwork is approximated
in this preview; its menu overlay is present in generated TUI JSON.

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
