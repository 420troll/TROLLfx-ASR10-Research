# Original editor descriptor layout: ROM37

A CPU trace of ROM37 VAR1 confirms a 12-byte editor descriptor record with a 12-byte stride. The runtime handler at `0xF8ADC6` receives the descriptor in A3, reads the retained parameter through A6, and compares the signed value against the bounds in descriptor bytes +2 and +3. For the Phase Center record, those bytes are `0x80` and `0x7F`, matching runtime D1 = −128 and D2 = +127. The field ordinal is a big-endian word at +4..+5; observed examples include ordinals 0, 1, 3 and 4.

The Phase Center descriptor was observed both in firmware memory at `0xFFFADB1C` and copied into active RAM at `0x0002A4E0`, with identical bytes `03 03 80 7F 00 04 01 EF 01 8C 00 FF`. The adjacent records at `0xFFFADAE4`, `0xFFFADAF0` and `0xFFFADB10` confirm the 12-byte stride.

The meanings of offsets +0..+1 and +6..+11 are not claimed. Their bytes are preserved in [`editor-descriptor-layout.json`](../research/evidence/ar-dsp-lab-v01/editor-descriptor-layout.json). This finding describes the shared editor descriptor, not the yet-unrecovered slider ADC-to-parameter conversion.

The same trace identifies the data-entry slider's downstream update routine at `0xF8ADC6`. It clamps the target to the descriptor bounds and follows it from retained state at `0xCCE`. When the movement counter matches a configured endpoint, it snaps directly to D1 or D2. Otherwise, helper `0xF8AE7E` computes a rounded fraction `round(delta × CC8 / CC6)` and the handler advances the retained value by that amount. A captured ROM37 sample had CC6=CC8=`0x00AD`; this implies a one-unit move for a nonzero delta when that helper path is used. The capture did not isolate the upstream mapping from ADC channel 5 to the target D3, so no complete slider conversion formula is asserted.

## Provenance

Derived from an instrumented original-OS CPU trace with firmware and raw trace kept local. Exact bytes, offsets, evidence hash and tool commit are recorded in the JSON. No production source was changed.
