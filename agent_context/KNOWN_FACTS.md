# Verified project facts

## Touchscreen and ABI

- The two-page contract and parameter indices are documented in [`ASR10_TOUCHSCREEN_FIRST_V1.md`](../docs/ASR10_TOUCHSCREEN_FIRST_V1.md): MAIN indices 0–4; EFFECT direct HALL DECAY 29, EDIT slots 46–53, bank 54, visibility flags 55–63. ABI remains 64 entries with existing IDs/order/state meanings.
- HALL direct decay is index29, displayed 0–99. Slot3/index48 is a duplicate/mirror that rejects writes; do not expose it. Slot4/index49 is the verified HFD 31/32 route. Visibility flags gate presentation, not DSP capability. Unsupported edit knobs stay hidden.
- The pinned SDK requires static TUI and Q-Link JSON. `visibleWhen` can gate supported controls; no plugin callback supplies touch-only controls or dynamically changes the map. Current package records Screen/Program Qs as unassigned (`-1`). Package contract is in [`ASR10_TOUCHSCREEN_LAYOUT_REVIEW_V1.md`](../docs/ASR10_TOUCHSCREEN_LAYOUT_REVIEW_V1.md).
- SDK commit `4521c247a2deae30efb9e93d53fc8f9390c51e81`; Zig `0.17.1`; target ARM32 is ARMv7-A hard-float, with ARM64 also built. See candidate manifest and [`ASR10_FORCE_RELEASE_VERIFICATION_V1.md`](../docs/ASR10_FORCE_RELEASE_VERIFICATION_V1.md).

## Rapid edit / pending write

- **Verified diagnosis:** HALL edits schedule ordered five-register groups through a deferred frame queue. A 0→99 request leaves 290 events (58 groups) after the first group and drains five events per processed frame over 58 frames. A new 0 target while that work is pending is accepted after generation 1 applies, queues 490 remaining events, and drains over 98 frames. The trace contained 158 complete ordered groups matching both original OS step paths, without duplicate index48 writes; generation 2 applied raw/display 0 and 10,000 further frames produced no queue growth or writes.
- This is expected deferred-write behavior, not evidence of lost writes. The touchscreen-only changes leave the callback/queue unchanged. Evidence and caveats: [`ASR10_TOUCHSCREEN_LAYOUT_REVIEW_V1.md`](../docs/ASR10_TOUCHSCREEN_LAYOUT_REVIEW_V1.md).

## Candidate evidence and limitations

- Latest touchscreen candidate source is commit `2cbe369`. Manifest has `playable=false`, hardware editor gate blocked, SDK validation 0 errors/0 warnings, native binary-bound tests PASS, packaged audio test PASS. See [`ARTIFACT_INDEX.md`](ARTIFACT_INDEX.md).
- Screen previews and simulator tests validate generated layout/model behavior only. They do not prove Force rendering, touch hit handling, host visibility refresh, Q-Link dispatch or project recall on device.
- No physical Force validation or deployment is recorded. Exact candidate ARM32 QEMU validation is also outstanding. Do not claim V1.1 playable.
- Product uses private/local ROM and factory package assets in research and runtime workflows. Keep them, logs and captures outside Git. Never copy secrets into project notes.
