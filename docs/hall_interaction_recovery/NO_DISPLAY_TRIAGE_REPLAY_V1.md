# No-display triage replay (three representative cases)

This replay supplements three accepted no-display observations with direct CPU-mapped parameter-memory snapshots and dispatcher/host-register traces. It is deliberately a three-case triage, not a classification of all 233 observations.

The machine-readable record is [NO_DISPLAY_TRIAGE_REPLAY_V1.json](NO_DISPLAY_TRIAGE_REPLAY_V1.json). It binds each replay log to SHA-256 and records the accepted observation IDs and source-log hashes. Raw trace logs remain private under `/home/gamer/research/private-results/asr10-no-display-triage-20261128/memory-traces/`.

## Findings

- **Slot 14 / MOD SRC1:** The target selector dispatches on the no-change Up action read A6 byte `0x0B` and issue no host request. Down reads `0x0A`, and the restoring Up reads `0x0B`; both later actions issue writes. The LCD and post-edit raw value are restored. This reproduces the no-write case at the target dispatch level.
- **Slot 14 / PRIMARY SEND LEV:** The display remains `+99`; the handler reads `0x7F`. The replay Up tap contains two target dispatches: the first changes GPR `0x8A` from `0x600000` to `0x7F0000`, and the second repeats `0x7F0000`. Thus this replay does not strictly reproduce a window with only an unchanged commit. The difference is retained.
- **Slot 31 / BUS1 MIX:** The display remains `99`, raw byte `0x7F`. Dispatch 610 changes GPR `0x7C` from zero to `0x7FFF00`; dispatch 621 later requests unchanged `0x7C` and `0x7D` values. The Down and restoring Up read `0x7E` then `0x7F`; their target commits are same-value. The earlier changed `0x7C` commit is temporally within the Up action window, but the repeated 621 commits do not themselves change state. Direct parameter causality is not established.

Each run completed with exit code 0. Pre-edit and post-restore idle windows had zero host requests. The transition action sequence returned the visible value and post-action A6 byte to its observed starting endpoint. A direct A6 snapshot at field-selected idle before the first dispatcher call was not captured; the artifact does not turn an inferred pre-value into a direct measurement.

The flat `--dump-ram` snapshots are excluded: they disagree with the CPU-mapped `ESP_PARAM_MEM` values at the nominal A6 addresses, and the memory mirroring has not been explained. No audio analysis was run. Dispatcher and register events are reported as temporally associated evidence only, not proof of musical parameter causality.

## Validation

Run `python3 -m pytest -q tests/test_no_display_triage_replay.py` where pytest is installed. This environment lacks pytest; both test functions were executed directly with Python and passed, including SHA-256 checks against the preserved private logs.
