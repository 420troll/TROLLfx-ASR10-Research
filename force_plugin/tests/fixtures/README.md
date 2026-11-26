# Frozen legacy HALL DECAY chunks

`hall_decay_legacy_v2_0.chunk` and `hall_decay_legacy_v2_1.chunk` are frozen
MPCP version 2 state chunks with all 64 parameter records and no private extra
state. They use the stable parameter identities from the pre-HDC1 plugin ABI.
The two files encode historical choice indices 0 and 1 in both
`factory_v4_slot1_decay_time` and its third EDIT-slot route,
`factory_edit_slot_3`, as matching plain and normalized floats. The route copy
preserves the old editor state that is applied during the first process block.

The payloads were captured directly from the pre-change plugin's VST2
`effGetChunk` serializer after `effSetParameter` index 29 was set to 0 and 1.
The fixture plugin was compiled from commit `e5bdee257781fde46829df61ac474a58613e9bff`
with the unmodified SDK commit `4521c247a2deae30efb9e93d53fc8f9390c51e81`.
Its temporary plugin binary SHA256 was
`24f5ed7e675852310d60cb198f4346c606bfec6c604e628e1ef3dac80ee09a9b`.
The chunks contain the original 64 parameter records, the original matching
plain/normalized index-29 values, and zero extra-state bytes. Tests load these
exact bytes through the public VST2 `effSetChunk` entry point. The
repository-owned SDK migration overlay must translate them to display 40/raw
52 and display 41/raw 53 respectively.
