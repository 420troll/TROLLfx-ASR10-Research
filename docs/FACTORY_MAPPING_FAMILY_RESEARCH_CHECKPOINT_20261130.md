# Factory Mapping-Family Research Checkpoint — 2026-11-30

The offline analyzer now consumes both the sparse reversible V2 point catalog
and the V05 adjacent-transition catalog. It preserves each source hash,
parameter identity, write order and signed 24-bit delta. The combined scan has
46 transition records, 8 exact ordered-destination/delta signatures, 9
cross-destination delta-vector candidates, and 18 multi-point register-pair
invariants. These are observations and leads, not recovered shared firmware
handlers or production mappings. See the machine-readable
[`FACTORY_MAPPING_FAMILY_CANDIDATES_V2.json`](FACTORY_MAPPING_FAMILY_CANDIDATES_V2.json).

## Family evidence and limits

- HALL/ROOM LOW FREQ DECAY both show a `+0x010000` adjacent write to GPR `0x5B`.
- HALL/ROOM DETUNE RATE both show the same adjacent `0x6A` change; DETUNE AMOUNT has matching adjacent `0x68` deltas at different local anchors.
- HALL/ROOM PRE-DELAY both update ordered GPRs `[0x01, 0x08]` by `0x001E00` at the observed adjacent steps.
- ROM-07 PHASER RATE and ROM-08 FLANGER RATE reversibly show the same coefficient transition `0x3D7 -> 0x49C` at display `20 -> 21`, but write different destination groups (`0x8E` versus `0x84/0x85`). Neither capture identifies the parameter calculation handler. Extra traffic on `0x86` is not attributable from these traces.
- ROM-42 COMP RATIO observations at 4:1 and 5:1 match `floor(0x7FFFFF / ratio)`. The actual choice domain, infinity sentinel, and arithmetic-versus-table implementation remain unknown.
- ROM-49 BASS FC at 100/101 Hz writes `0x57/0x58` as exact signed 24-bit negatives. The frequency curve is not established.
- Reverb register pairs `0x6C/0x6D` sum to `0x7FFFFF` at the two recorded HFD points. ROOM bandwidth pair `0x02/0x00` has the same sum at its two recorded points. This arithmetic observation does not establish that either register pair has the same parameter semantics or handler.

No reviewed artifact identifies a shared 68000 selector/handler, complete
operation stream, or lookup-table routine across these candidate families.
HALL table snapshots point selectors `0x07`, `0x0B`, and `0x0C` at candidate
targets `0xFFF979CC`, `0xFFF97A4E`, and `0xFFF97A66`; invocation and calculation
semantics remain unverified. The observed `0xFFF97792` PC is a generic DSP host
write routine, not evidence of a shared parameter calculation.

Coverage remains 14 of 50 slots with some mapping evidence, 19 indexed
captured OS/register points, and zero mappings promoted here to full-domain,
end-to-end production status. The manual-derived count of 594 catalog entries
includes compound/documentation fields and is not a count of independent
implemented DSP controls.

## Next high-value traces

1. Matched HALL/ROOM LOW FREQ DECAY OS edit traces from identical checkpoints,
varying DECAY low/mid/high and reversing edit order. Trace from raw-state
mutation through handler entry/exit and ordered writes, not only the final GPR.
2. Matched PHASER/FLANGER rate traces at 20/21 plus separated anchors, with
no-edit controls and bounded dispatcher/handler/read tracing through the first
write burst.
3. Enumerate ROM-42's actual COMP RATIO choices before tracing all choices;
then sample common choices on ROM-46/47 to test routine reuse.
4. Repeat ROM-49 BASS FC anchors on ROM-42 and one ROM-33–36 effect. Test the
signed-pair invariant separately from the frequency-to-coefficient conversion.

These experiments should use the existing reversible editor runner and
initialized emulator checkpoints. Do not repeat the all-50 discovery pilot or
claim shared conversion formulas from two-point agreement.
