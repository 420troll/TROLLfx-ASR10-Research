# HALL DIFFUSION Directional Display/Raw Capture

This capture fills the raw-state gap in the earlier 198-transition HALL DIFFUSION display sweep. It records original OS 3.53 RAM state at the selector-06 dispatcher for each display edit. The machine-readable table is [HALL_DIFFUSION_DIRECTIONAL_DISPLAY_RAW_V1.json](HALL_DIFFUSION_DIRECTIONAL_DISPLAY_RAW_V1.json).

## Result

- The unchanged traversal completed 198/198 adjacent display edits: 78 down to 0, 0 up to 99, then 99 down to 78.
- Each transition has a selector `0x06` dispatcher snapshot with A6 at `0x02A6EF`; the raw byte is byte 0 at that address.
- The initial `78 → 77` edit captured both boundary states directly (`0x64 → 0x63`). The remaining transition's before state is the preceding transition's directly captured after state; each after state is directly present in its edit-window dispatcher snapshot.
- The two directional arrival tables jointly observe all raw bytes `0x00` through `0x7F`.
- 28 display values have direction-dependent raw arrivals. For example, display 51 arrives at raw `0x41` going up and `0x42` going down. This is a set of OS observations, not a conversion formula.
- The supplemental up transition `50 → 51` reads `0x40 → 0x41`, matching the earlier independent single-transition capture.
- The final state returns to the traversal start: display 78, raw `0x64`.

## Provenance and limits

Private trace: `/home/gamer/research/private-results/asr10-time-mod-control/hall-diffusion-raw-supplement-20261128/diffusion-198-cpu-transaction-trace.log`.

SHA-256: `db8f548e2e13726b75360115a15fdaa545167aeac72df198ea007980d3608041`.

The capture used existing runner actions, target displays, buttons and timing. `ESP_CALLER_TRACE=1` and `ESP_PARAMETER_TRACE_TRANSACTION=1` enabled existing diagnostic snapshots. WAV serialization was omitted and no audio analysis was run. The trace contains 211 dispatcher events overall; filtering each panel action window for selector `0x06` and A6 `0x02A6EF` yields at least one direct raw snapshot for each of the 198 edits. The first action has two matching snapshots; one per action is otherwise typical.

This table is specific to ROM-01 HALL, variation 1, the captured OS startup and this traversal. It establishes raw/display observations only. It does not establish coefficient arithmetic, audio behavior, production-plugin behavior, or applicability to other variations.
