# Shared callback body comparison: ROM02 and ROM09

The callback catalog associates absolute entry `0x02A684` with both ROM02 and ROM09, returning to `0x00781C` in each effect. The independent traces recorded 285 ROM02 entries and 284 ROM09 entries. A 64-byte memory window at this entry was extracted after selecting each effect; its SHA-256 is identical in both cases: `ba46d5de…afde2974`.

The decoded prefix performs indexed byte lookup, multiplies the selected word by a byte operand, adds a signed byte offset, clamps the result to 0..127, and loads A6 with `0x8000`. This confirms a genuinely shared absolute code prefix for these two effects. The capture hashes and decoded instructions are in [`shared-callback-body-comparison.json`](../research/evidence/ar-dsp-lab-v01/shared-callback-body-comparison.json); proprietary bytes and raw captures remain local.

This is a partial result. The 64-byte window does not prove the complete routine boundary, and the remaining 90 absolute entry addresses have not been compared. Relocated code identity and alternate entry points remain open.
