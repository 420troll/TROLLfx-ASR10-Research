# Focused build and QA commands

Run in `/home/gamer/worktrees/asr10-touchscreen-first`. Do not run build commands that overwrite `force_plugin/dist/candidates/` or the separate release worktree. Candidate toolchain evidence: SDK `4521c247a2deae30efb9e93d53fc8f9390c51e81`, Zig 0.17.1.

## Touchscreen/UI focus

```sh
python3 force_plugin/tools/test_catalog.py
python3 -m unittest discover -s tools/force_simulator/tests -p test_skin_layout.py -v
```

## Focused native VST route test

Requires SDK checkout and authorized local package assets; use paths already configured on the machine. The known focused method checks the unavailable EDIT SLOT4 route guard:

```sh
AKAI_FORCE_SDK=/path/to/AkaiForceSDK \
TROLLFX_FACTORY_PACKAGES_DIR=/path/to/local/validated-packages \
TROLLFX_HALL_DECAY_NATIVE_GATE=1 \
python3 -m unittest \
  tools.force_simulator.tests.test_native_integration.NativePluginIntegration.test_vst2_unmapped_edit_slot4_is_display_only_and_rejects_changes -v
```

The HALL decay path and queue regression coverage are documented in `ASR10_TOUCHSCREEN_LAYOUT_REVIEW_V1.md`; use its validated focused harness/report rather than re-running broad factory research.

## Candidate/release gates

`force_plugin/tools/build_candidate.sh --toolchain auto` invokes `build_release.py` and writes candidate outputs. Run only when explicitly assigned a fresh output target; do not run against or replace the preserved V1.1.0 candidate. `python3 force_plugin/tools/test_arm32_vst_qemu.py` must be configured to consume the exact candidate ARM32 binary before its result closes the current gap. The historical full regression (`python3 -m unittest discover -s tests -v`, release infrastructure test, `git diff --check`) is documented in `ASR10_FORCE_RELEASE_VERIFICATION_V1.md`; reserve it for integration/candidate milestones.
