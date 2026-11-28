# HALL DECAY/LFD exhaustive direct-call result

The original OS 3.53 selector `0x03` handler at `FFF9792C` and selector `0x05`
wrapper at `FFF97922` were each directly executed for the full requested grid:
128 DECAY raw bytes (`00..7F`) × 256 LFD raw bytes (`00..FF`, signed int8),
32,768 pairs per entry path. This runs the original 68000 instructions from
the hash-verified private boot ROM in Musashi. Only the host-write bridge is
stubbed, to record D1 (GPR destination) and D2 (24-bit value).

The complete batch finished in 24.558 seconds including compilation. Every
pair passed:

- GPR `6E` is the unmodified DECAY raw byte in the high byte.
- GPR `5B` follows the signed LFD plus DECAY arithmetic, saturates the sum to
  `0..127`, subtracts DECAY, and packs the preserved DECAY low byte. For the
  negative-sum branch, original code clears that low byte.
- GPRs `03/04/05` match the shared helper `FFF97998` after the operation
  stream clamps DECAY to `0C..4C`. For a fixed DECAY input, that triple is
  identical across all 256 LFD bytes.
- The direct selector-03 and selector-05 wrapper outputs are byte-identical
  for all 32,768 pairs.
- With the coefficient enable flag zero, 9 additional boundary probes emitted
  only `6E/5B` and skipped `03/04/05`.

The derived-output digest for each entry path is
`e7356800e4d2a53e30416cf9441fe4ff97829f3ef1019c1050f9d6f740fd7fb1` over
canonical rows `(decay, lfd-byte, 6E, 5B, 03, 04, 05)`; both paths match. The
grid also matches five previously captured complete OS write groups and five
captured GPR `5B` boundary examples. The report includes branch counts,
firmware/code-range hashes, capture provenance and run time. ROM bytes, table
payloads and full per-pair output rows are not stored in Git.

This establishes the bounded HALL Variation-1 code path for the tested
operation-stream fixture. It does not recover display-to-raw conversion or
extend the result to other variations/effects.

Reproduce the batch with the private verified ROM:

```sh
python3 tools/firmware_parameter_engine/hall_joint_direct_probe.py \
  --boot-rom /path/to/private/bootrom-interleaved-private.bin \
  --sha256 fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf \
  --full-grid --output /tmp/hall-joint-exhaustive.json
```
