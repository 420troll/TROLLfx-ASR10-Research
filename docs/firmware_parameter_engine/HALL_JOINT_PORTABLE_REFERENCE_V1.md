# Portable HALL Variation-1 DECAY/LFD reference

`tools/firmware_parameter_engine/hall_joint_reference.py` provides a
dependency-free reference implementation of the verified OS 3.53 joint
DECAY/LFD register path. It is limited by design to the exact
`ROM01_HALL_VARIATION_1_DECAY_LFD_STREAM_V1` operation layout and Variation 1;
it rejects unknown layouts, variations, input domains, and entry routes.

For raw DECAY `d` (`0..127`) and LFD state byte `b` (`0..255`, interpreted as
signed int8), the ordered writes are:

```text
GPR 6E = d << 16
t = d + signed_int8(b)
q = clamp(t, 0, 127) - d
GPR 5B = (q & 0xFF) << 16 | (0 if t < 0 else d)
```

When the Variation-1 coefficient stream gate is nonzero, the reference also
clamps DECAY to `[0x0C, 0x4C]`, sets `x = clamped_d << 8`, and executes the
operations from `FFF97998` with Motorola 68000 widths:

```text
GPR 03 = (x << 8) & 0xFFFFFF
neg = (-x) & 0xFFFF
GPR 04 = (neg << 8) & 0xFFFFFF
p = sign16(neg) * sign16(x)                  ; signed MULS, 32-bit result
GPR 05 = (sign32((p + 0x3FFFFFFF) mod 2^32) ASR 7) & 0xFFFFFF
```

A zero coefficient gate leaves the `6E/5B` writes active and suppresses only
`03/04/05`. The selector-03 direct entry and selector-05 predecrement wrapper
produce identical writes for the supported stream. The oracle pins the OS
image hash and the analyzed code hashes in its module metadata; its API takes
the named validated layout and variation explicitly so callers cannot silently
reuse this mapping for another effect.

## Differential evidence

The differential validator directly runs the original 68000 handlers from
the private OS 3.53 image using the existing Musashi probe. It compares both
entry routes against the portable implementation for all 32,768 DECAY × LFD
raw-byte pairs, then compares nine zero-gate cases and the existing captured
fixtures. The summary is
`HALL_JOINT_PORTABLE_REFERENCE_DIFFERENTIAL_V1.json`: 32,768 pairs, zero
mismatches, and identical direct, wrapper, and portable canonical SHA-256
`e7356800e4d2a53e30416cf9441fe4ff97829f3ef1019c1050f9d6f740fd7fb1`.

Run the differential check with a local verified ROM:

```sh
python3 tools/firmware_parameter_engine/validate_hall_joint_reference.py \
  --boot-rom /path/to/private/bootrom-interleaved-private.bin \
  --sha256 fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf \
  --output /tmp/hall-joint-reference-differential.json
```

Focused tests require no private ROM:

```sh
python3 -m unittest tools/firmware_parameter_engine/test_hall_joint_reference.py
```

The portable implementation and summary contain derived formulas and hashes
only; no ROM or per-pair register output rows are committed.
