# FxParmType selectors 1C/1D: descriptor helper paths

## Finding

Selectors `0x1C` and `0x1D` dispatch to `0xFFFB792C` and `0xFFFB799C` in the correctly mapped original OS 3.53 boot ROM. The two routines are paired parameter-descriptor helpers. Their decoded work selects a parameter-type record from an OS table, copies descriptor bytes into calculated OS memory destinations, and calls shared validation/value-conversion helpers. The captured windows contain **zero ES5510 host writes and zero DSP-use events** for each selector invocation. They do not establish a DSP coefficient mapping.

The strongest supported classification is OS parameter metadata/value-field preparation, likely used by parameter presentation or editor state. The actual rendered LCD text is not present in this capture, so these routines should not be described as the complete display formatter.

## Static code identity

Image: private interleaved boot ROM mapped at `0xFFF80000`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`.

| Selector | Entry | File offset | End (exclusive) | Bytes SHA-256 |
|---|---:|---:|---:|---|
| `0x1C` | `0xFFFB792C` | `0x3792C` | `0xFFFB799C` | `65300d00b787ec8e68518f99433e95e051f544e921b7169c96351fcd74487eb5` |
| `0x1D` | `0xFFFB799C` | `0x3799C` | `0xFFFB7A14` | `ca01b9974170485d0a6b4ec173a3217cf9326666b5da94f0944f54d568b609b2` |

Both entry routines save A2, load the OS data base from absolute word address `0x0E92` into A1, and inspect bytes in the A6 record (`5(A6)`, `(A6)`, and `-1(A6)`) to choose common or special branches. Both call shared helpers at `0xFFFB789C`, `0xFFFB78A8`, `0xFFFB7A9E`, and conditional conversion callbacks. Selector 1D is structurally parallel to 1C but advances the shared metadata pointer by eight bytes before its primary pair of field accesses; its corresponding fast path is also eight bytes later (`0xFFFB7A10` versus `0xFFFB7998`).

Relevant helper semantics visible in the same ROM:

- `0xFFFB789C`: set A2 to `A1 + word(A1+0x38) - 0x0E`.
- `0xFFFB78A8`: read index byte `(A6)`, use it to select a word from the table addressed by `A1 + word(A1+0x36)`, then set A2 to `A1 + selected_word`.
- `0xFFFB7A9E`: if A0 is in `[0, 0xF7FFFF]`, copy three bytes from `1(A2)..3(A2)` to `1(A0)..3(A0)`.
- `0xFFFB7AC2` and related callbacks branch on the copied descriptor type and may obtain a word-valued field through A1-relative metadata. Their values are not DSP writes in the sampled paths.

Thus the repeated A1-relative accesses and three-byte copies target OS metadata/value structures. The callbacks include comparisons and conditional callbacks (`0xFFFB7A14`, `0xFFFB7A60`, `0xFFFB7AFA`, `0xFFFB7AC2`); code identity alone does not justify assigning user-facing names to the fields.

## Runtime sample and paired relation

Source trace: `/home/gamer/research/private-results/asr10-no-display-triage-20261128/memory-traces/lcd_unchanged_register_changed.log`, SHA-256 `6ad76e5b39af739ae87dad377b3512ca5b368c8130c55d013b9dc434c294fc0c` (private; not redistributed). The companion summary log SHA-256 is `613fab1be398422184eee56e22bc43db69a0f05610da7f08f838effc231af62a`.

The representative paired sample is group 11:

| Selector | Dispatch | A3 descriptor | A2 argument start | A6 record | A1 data base | A6 bytes at entry |
|---|---:|---:|---:|---:|---:|---|
| `0x1C` | 165 | `0x00FA1B38` | `0x00FA1B41` | `0x00FA1D33` | `0xFFFA1908` | `00 00 00 00 00 FF FF 40` |
| `0x1D` | 169 | `0x00FA1B60` | `0x00FA1B69` | `0x00FA1D3D` | `0xFFFA1908` | `01 00 00 7F 00 FF FF 3F` |

The absolute pointer slot is `0x00000E92`, whose observed value is `0xFFFA1908`.

At the 1C callback, the trace follows `0xFFFB792C`, reads the global offset at `A1+0x38` (`0x00B0`), obtains the common structure, then reads its `+4` field (`0x023A`). It also reads the type-index table at `A1+0x36` (`0x0074`) using `(A6)=0`, then reads indexed value `0x00BC`. These resolve A1-relative metadata records consulted by the helper chain. For selector 1D, the corresponding calls use the same roots with the eight-byte-shifted record layout. These are metadata lookup values, not parameter-to-GPR coefficients.

Across the captured log, selectors 1C and 1D each execute 19 dispatch windows (groups 11–29). Every window has zero `ESP_PARAM_HOST_REQUEST` and zero `ESP_PARAM_DSP_USE` records. The callbacks do write stack bookkeeping and the trace has some OS-RAM writes, so “no DSP writes” must not be misreported as “no memory writes.” In group 11, for example, the selector-1C window has six tracked RAM writes, and selector-1D has nine; most are return/working-stack writes. A few writes observed at PC `0x0071DC` are dispatcher-site effects and are not attributed to the selector body.

The `A6+5` values are `0xFF` in both representative entries, taking the sentinel branch. The comparison/mismatch callbacks and any non-sentinel output path are statically present, but this sample does not dynamically exercise all branches. Pairing is therefore established by static code structure and same-group adjacent runtime dispatches; it is not evidence that every 1C and 1D operation is a semantic pair for every effect.

## Validation and limits

The boot ROM was imported into Ghidra 12.1.4 as raw big-endian Motorola 68000 at base `0xFFF80000` (`68000:BE:32:default`); linear instruction ranges and direct helper bodies were disassembled from the exact entries above. The original trace independently confirms dispatcher table targets and reaches both handler PCs.

The machine trace records no direct ES5510 host transaction in these selector windows. No effect-specific register identity, coefficient formula, parameter display name, or complete rendered LCD output is inferred. The runtime sample is one representative nested editor state; it does not validate every effect or every conditional branch.

Recheck local provenance:

```sh
sha256sum /home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin
sha256sum /home/gamer/research/private-results/asr10-no-display-triage-20261128/memory-traces/lcd_unchanged_register_changed.log
```
