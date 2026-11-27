# HALL V1.1 production index-29 integration

> The earlier fixed Q-Link map described below is historical. The current
> touchscreen-first skin leaves all Screen Mode and Program Mode Q-Links
> unassigned while retaining direct touch controls; see
> [ASR10_TOUCHSCREEN_FIRST_V1.md](ASR10_TOUCHSCREEN_FIRST_V1.md). VST parameters
> and HALL DSP behavior are unchanged.

Branch: `feature/asr10-force-pc-gui-simulator`
Base: `e5bdee257781fde46829df61ac474a58613e9bff`
Upstream HALL state evidence: Codex 1 `64d893ff6c396c366d13187db27e40601d41da14`

## Host parameter and DSP behavior

The two static pages are `MAIN` and `EFFECT`. HALL DECAY uses the existing
VST2 parameter index 29 and exact host identity `factory_v4_slot1_decay_time`
(`DECAY TIME @ 01`). Its normalized host range now represents integer display
values 0–99. Each accepted display edit follows the original OS directional
raw-step path; it does not infer raw state by inverting the display. A unique
HALL write generation is acknowledged only after that edit's final five-GPR
group has applied. Other parameter groups cannot acknowledge it.

The runtime retains all 128 raw states and their duplicate display buckets.
The default observed state is raw 52 / display 40. Raw 51 also displays 40 and
remains distinct. Down from 52 reaches 50; Up from 50 reaches 51; Up from 51
skips duplicate raw 52 and reaches 53. Variation 2 remains unsupported; its
separately observed raw 0 does not establish safe switching/restoration.

High-frequency damping is not exposed in the skin. The existing 64 VST2
parameter names, IDs, and indices are retained, and all 50 factory slots are
preserved.

## Saved projects and compatibility limits

New MPCP v2 chunks store a versioned HDC1 extension with the exact applied raw
state. Loading it restores both raw identity and display, including duplicate
display values. A narrow SDK overlay migration recognizes only extension-free
legacy MPCP v1/v2 records for index 29 with the old plain/normalized 0/0 or
1/1 values. It maps them to display 40/raw 52 and display 41/raw 53. Explicit
chunk restore state takes precedence over an in-memory startup cache. Unknown
HDC extension versions are ignored without interpreting them as legacy data.

The migration hook is carried as
`force_plugin/patches/mpc_plugin_legacy_state_migration.patch`; the build checks
SDK base commit `4521c247a2deae30efb9e93d53fc8f9390c51e81`, base header SHA256
`d77aaf02e97d1e25ca852e4577c22f1a3edbae06d7c597fcb3c69ea296e27492`, and
patched header SHA256
`d883affa81635e1e63c67faedf6ff5a248be8c5098849c749fd05e2a22619ac0`. The SDK
checkout stays unchanged; builds apply the patch to a temporary isolated copy.

Legacy VST automation lanes remain a limitation: old and new index-29 values
both arrive through `effSetParameter` without chunk-version context, so the
host callback cannot distinguish a historical binary 0/1 lane from a new
display 0/1 lane. The verified migration covers saved chunks only. Do not
claim old automation semantic compatibility without a target-host test.

The appended `factory_edit_slot_3` parameter at index 48 also retains its
identity and position. For HALL it addresses the same decay control as index
29, so its formatted value is `DECAY TIME 0-99: <display>` and its normalized
record mirrors index 29. The hidden duplicate rejects writes while HALL is
selected to prevent two independent values from competing for one DSP control.
This preserves the parameter record and index; it does not claim playback
compatibility for a legacy HALL Q3 automation lane. The original Q3 mapping
continues to route for other effects where it remains a distinct supported
parameter.

## Generated Force skin and Q-Links

The generated skin has two tabs. MAIN visibly contains the on-screen bypass
toggle. The pinned SDK generator initially auto-assigned bypass parameter 4 to
MAIN Q5, so the release builder now writes the locked reviewed map after SDK
generation:

- MAIN Q1–Q4: parameters `[0, 1, 2, 3]`; Q5–Q16 unassigned.
- EFFECT Q1: parameter `29`; Q2–Q16 unassigned.

The `HALL DECAY` label is a static text widget next to the knob. The SDK's
supported host parameter label remains `DECAY TIME @ 01` to preserve the
registered host identity.

Native-target SDK build and `gen_ui.py` artifacts from the isolated overlay:

- Directory: `/tmp/trollfx-asr10-sdk-ui-mz9qry0r/Plugin Skins`
- `TUI.json` SHA256: `49720d938e8ee5f2a944e387917132009da60af42070a10a6a59943fdb2ea077`
- Locked `Q-Links.json` SHA256: `cdf0ef4e9a77350e37c6c3a4c4926a2bc609a1d97ae09a1d167aa12186166970`
- SDK-generated map before locking: MAIN `[0,1,2,3,4,-1…]`, EFFECT `[29,-1…]`.

## Focused validation

The following focused checks passed in the development worktree:

- `AKAI_FORCE_SDK=/tmp/trollfx-sdk-overlay force_plugin/tools/test_es5510_backend.sh` — native backend/provider and VST wrapper audio pass; all 50 slots eligible.
- `TROLLFX_HALL_DECAY_NATIVE_GATE=1 AKAI_FORCE_SDK=/tmp/trollfx-sdk-overlay TROLLFX_FACTORY_PACKAGES_DIR=/home/gamer/asr10-force-assets-v1 python3 -m unittest discover -s tools/force_simulator/tests -p 'test_native_integration.py' -k legacy_mpcp` — real `effSetChunk` migration fixtures pass for 0→40/raw52 and 1→41/raw53, with generation-matched five-GPR writes.
- The same unittest command with `-k index29_production` — all display values 0–99 through production index 29 pass; low, middle, and high audio renders use independent plugin instances.
- The same command with `-k all_128_raw_states` — all 128 raw states save/reload through ordinary VST2 chunks, including duplicate-display states.
- The same command with `-k full_range_actual_audio_lab_pair` — production VST2 audio at displays 10 and 90 passes with generation-matched writes.
- The same command with `-k unknown_hdc` — unknown HDC version and valid HDC1 non-remigration checks pass.
- The same command with `-k parameter_edit_during_startup` — startup parameter ordering, queued/applied status, and exact raw53 GPR group pass.
- `TROLLFX_GENERATED_SKIN_DIR='/tmp/trollfx-asr10-sdk-ui-mz9qry0r/Plugin Skins' python3 force_plugin/tools/test_catalog.py` — source catalog and exact generated MAIN/EFFECT, bypass, and Q-Link bindings pass.
- `AKAI_FORCE_SDK=/mnt/c/Users/Gamer/research/AkaiForceSDK python3 -m unittest discover -s force_plugin/tests -p 'test_release_infrastructure.py'` — 7 overlay, candidate-destination-preservation, rollback, and marker tests pass.

The backend test build emits existing `-Wmismatched-new-delete` warnings from
its test-only custom allocator. No Force installation or running Force state
was changed. Physical encoder dispatch and project recall remain unverified;
the candidate remains unplayable until QA accepts the exact binary and Force
hardware validation is authorized and completed.
