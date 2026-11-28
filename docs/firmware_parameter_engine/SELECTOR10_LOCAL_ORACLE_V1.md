# Selector 10 local table oracle

`tools/firmware_parameter_engine/selector10_oracle.py` reads the private,
verified OS 3.53 interleaved boot-ROM image in place. It refuses a different
image hash and independently checks the selector-10 table-range hash. No ROM
or table payload is copied into the repository.

The decoded operation is:

```text
word = BE_U16(image[0x3A902 + 2 * raw : 0x3A904 + 2 * raw])
GPR_value = (word << 8) & 0xFFFFFF
```

Query a raw byte:

```sh
tools/firmware_parameter_engine/selector10_oracle.py \
  --boot-rom /path/to/private/bootrom-interleaved-private.bin \
  --sha256 fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf \
  --raw 0x6e --destination-gpr 0x89
```

Verify the three previously captured runtime examples together:

```sh
tools/firmware_parameter_engine/selector10_oracle.py \
  --boot-rom /path/to/private/bootrom-interleaved-private.bin \
  --sha256 fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf \
  --verify-captures
```

The verified examples are raw `6E -> 4E7900` to GPR `89`, `60 -> 347200`
to GPR `8F`, and `2A -> 05E200` to GPR `99`; all three match recorded request,
commit, and first-DSP-use observations. These are three spot checks, not a
complete range or musical-semantics claim. Machine-readable provenance is in
`SELECTOR10_LOCAL_ORACLE_V1.json`; the original OS routine evidence remains in
`SELECTOR10_TABLE_TO_GPR_V1.md`.

The unit test uses a synthetic image fragment to verify byte indexing and
shift behavior without needing the private firmware:

```sh
python3 -m unittest tools/firmware_parameter_engine/test_selector10_oracle.py
```
