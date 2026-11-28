# HALL selector 03/05 joint DECAY/LFD direct-call grid

This is a bounded execution of the original OS 3.53 68000 handlers in a small
Musashi runner. It complements the existing OS capture sweeps and does not
repeat them. The runner verifies the private interleaved ROM SHA and exact
handler/helper code ranges, then executes selector `0x03` at `FFF9792C` and
the selector `0x05` wrapper at `FFF97922` against the same state and captured
Variation-1 operation-stream bounds. The host-write entry is replaced by a
minimal RTS stub that records its D1 destination and D2 24-bit value.

The 4-by-9 grid uses DECAY bytes `00`, `34`, `35`, and `7F` with signed LFD
bytes `80` (-128), `CB` (-53), `CC` (-52), `00`, `06`, `07`, `08`, `4C` (+76),
and `7F` (+127). Every grid pair produced the same ordered five writes through
both entry routes. With the captured coefficient flag enabled, GPRs `03/04/05`
come from shared helper `FFF97998` after the operation stream clamps DECAY to
`0C..4C`. GPR `6E` retains raw DECAY and GPR `5B` packs the signed LFD-derived
delta with raw DECAY. Setting the coefficient flag to zero suppresses only
the `03/04/05` triple, while `6E/5B` still emit.

The direct call's low/mid/high values are checked against the existing
independent OS traces: five exact full groups in the small joint-capture grid,
five packed-`5B` edge examples from existing range captures, and 210 ordered
DECAY groups over all 128 raw bytes in the pre-existing DECAY log. The latter
groups have zero mismatches for the helper triple under the `0C..4C` clamp.
The original LFD range log also has 385 completed LFD steps at fixed DECAY
`34`, with zero `5B` formula mismatches. These are reused files and evidence;
no panel navigation or new range sweep was run.

The result does not establish parameter-display conversion, meaning for other
effect variations, or applicability outside HALL Variation 1. The exact grid
outputs, pinned image/code hashes, pre-existing trace hashes and capture-match
flags are in `HALL_JOINT_DIRECT_CALL_GRID_V1.json`. The private firmware and
trace payloads remain local.

Reproduce with:

```sh
python3 tools/firmware_parameter_engine/hall_joint_direct_probe.py \
  --boot-rom /path/to/private/bootrom-interleaved-private.bin \
  --sha256 fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf \
  --check-zero-flag --output /tmp/hall-joint-grid.json
```

The unit tests validate the signed boundary, coefficient clamp and captured
group fixture without requiring private firmware:

```sh
python3 -m unittest tools/firmware_parameter_engine/test_hall_joint_direct_probe.py
```
