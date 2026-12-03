# Signed parameter editing: ROM37 Phase Center

This is an incremental CPU-trace finding from the original OS editor. It does not
repeat the callback catalog or the unsigned ROM37 Width probe.

## Result

ROM37 VAR1 `PHASE CENTER` uses a signed retained byte and the display-conversion
lookup at `0xFFF825A9`. The editor sweep observed every displayed integer from
−99 through +99, including zero, and traversed the full domain in both
increment and decrement directions. The CPU read trace covers all 128 table
indices. The complete derived table and capture counts are in
[`signed-parameter-editing.json`](../research/evidence/ar-dsp-lab-v01/signed-parameter-editing.json).

The direction operand is D7: increment is `0x00000001`; decrement is
`0xFFFFFFFF`. The shared lookup helper compares the current display-table byte
with the byte at the adjacent raw index. When the adjacent entries are equal,
`0xFFF8AEAA` executes `add.b D7,(A6)` to advance across the plateau, after which
the shared editor handler applies its outer single-byte step. The helper's
adjustment follows the requested direction, so duplicate display values are
skipped when editing either way. The trace records 28 adjacent duplicate table
pairs.

The active descriptor is at `0x0002A4E0`, and the retained raw field is the byte
at `0x0002A6A2`. A representative negative step is −21/raw `0xE5` to −22/raw
`0xE4` with D7=`0xFFFFFFFF`; table magnitudes 21 and 22 differ, so only the
outer edit write is needed. At the signed zero crossing, the observed display
sequence is +1, 0, −1 and the raw byte sequence includes `0x01`, `0x00`,
`0xFF`, `0xFE`.

The observed display endpoints map to signed raw examples −99/raw `0x81` and
+99/raw `0x7F`. The shared handler obtains signed lower and upper byte bounds
from descriptor offsets +2 and +3. This sweep verified the displayed domain and
those endpoint states; it did not press beyond either endpoint to test rejected
extra key events.

## Reproduction and provenance

The private capture was made with the instrumented OpenASR CPU read/write hook
while editing ROM37 VAR1 Phase Center. It began at −21, decremented to −99,
incremented to +99, then decremented to −99. No firmware image or raw log is
included in this repository. The derived JSON contains a SHA-256 fingerprint
of the private trace, the OpenASR source commit, all table bytes, the observed
range, and the write-path summary. Independent static verification of the
128-byte table extent is attributed there to the private firmware source
checkpoint.
