> **Superseded static decode:** The prior OS-floppy-payload import at `0xFFF80000` was the wrong image for runtime code at `0xFFF97A2C`. The captured HFD dispatch and host-write records below remain valid evidence, but the static handler transcription and helper conclusions in this historical note are invalid. See [the corrected boot-ROM revalidation](HALL_SELECTOR0A_BOOTROM_REVALIDATION_V1.md), which uses the interleaved boot ROM (SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`). Historical text is retained for auditability.

# HALL HI FREQ DAMPING selector-0A handler trace

This note correlates the existing OS 3.53 HFD `31 -> 32` capture with the original OS payload at the directly observed handler entry `0xFFF97A2C`. It identifies the callback wrapper and ordered host writes, but does **not** recover the coefficient arithmetic: the called helper bodies are outside the imported OS payload.

## Observed HFD state and writes

The accepted one-edit trace logs selector `0x0A` with descriptor `A3=0x02A4F6` and `A6=0x02A6F0`. The parameter byte at `A6+0` is `0x28` in the first captured state and `0x29` in the following state; the panel capture labels the edit `HI FREQ DAMPING=31 -> 32`. The ESPCALL snapshots show these ordered writes for those states:

| HFD display | `A6+0` observed | First write | Second write | Return PC snapshots |
|---:|---:|---|---|---|
| 31 | `0x28` | GPR `0x6D = 0x280000` | GPR `0x6C = 0x57FFFF` | `0xFFF97A38`, `0xFFF97A4C` |
| 32 | `0x29` | GPR `0x6D = 0x290000` | GPR `0x6C = 0x56FFFF` | `0xFFF97A38`, `0xFFF97A4C` |

The output order is therefore `6D`, then `6C` for these captured state updates. The `6D` payload is consistent with a zero-extended copy of the byte observed at `A6+0`; this is a two-state observation, not a full-domain signedness or conversion proof. `6C` changes by one in its most significant byte (`57 -> 56`) while the low 16 bits remain `FFFF`. No unit, general scaling law, or interpolation rule is established.

## Static handler decode

The private OS 3.53 payload was imported as big-endian Motorola 68000 code at `0xFFF80000`. Ghidra 12.1.4 decodes the handler entry as:

```text
FFF97A2C  beq.b  FFF97A3C
FFF97A2E  jsr    FFFF9F5A.w
FFF97A32  jsr    FFFF9FA8.w
FFF97A36  jsr    FFFFA008.w
FFF97A3A  bra.b  FFF97A40
FFF97A3C  jsr    FFFF9F5A.w
FFF97A40  jsr    FFFF9F6C.w
FFF97A44  jsr    FFFF9F54.w
FFF97A48  move.w (SP)+,(FFFF838E).w
FFF97A4C  tst.b  (FFFF843F).w
FFF97A50  beq.b  FFF97A54
FFF97A52  bsr.b  FFF97A72
FFF97A54  jmp    FFF955DA.l
```

The trace's first host write returns at `0xFFF97A38`, immediately after the call to `0xFFFFA008`; the second returns at `0xFFF97A4C`, after the common call to `0xFFFF9F54`. This correlates the two observed outputs with two calls in the selector-0A handler path. The body contains status-dependent branches, but no visible arithmetic on the HFD byte. Its helper targets (`0xFFFF9F5A`, `0xFFFF9FA8`, `0xFFFFA008`, `0xFFFF9F6C`, and `0xFFFF9F54`) are outside the imported OS payload. The trace evidence does not show which of those helpers reads the byte, whether it is interpreted signed or unsigned internally, or where/how `0x6C` is calculated.

Accordingly, selector 0A is **not demonstrated to be a generic register-list loop**: the visible callback wrapper invokes ordered helper calls, with the two captured writes returning at distinct call sites. It is also **not a recovered HFD coefficient calculator** because the relevant helper implementations are unavailable. The evidence supports an HFD-associated two-write callback path and the observed two-point values only.

## Selector 0x02 and GPR 0x7C/0x7D

In the same capture, the separate selector-0x02 descriptor (`A3=0x02A49A`, `A6=0x02A6EA`, descriptor bytes `02 7C 7D`) is followed by GPR `0x7C=0x3D0000` and GPR `0x7D=0x7FFF00`. Both host snapshots use caller `0xFFF97694`. The OS payload decodes `0xFFF97694` as `jsr 0xFFFF9B28.w` followed by `jmp 0xFFFF9BFA.w`, consistent with a shared host-write/interpolation path rather than the selector-0A body. This establishes that selector 0x02 is an independent source of a `7C/7D` pair in this scenario; it does not establish that every later `7C/7D` write in the HFD gesture has the same source.

## Evidence provenance and reproduction

Private input artifacts remain local. Their hashes identify the exact inputs without distributing ROM or trace payloads:

| Artifact | Local path | SHA-256 |
|---|---|---|
| OS 3.53 payload | `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/os353-payload-private.bin` | `2f9db68847002ce0af4c9ab4f364f12d27088ef1f02edc5c4971012f6cb5ee90` |
| OS 3.53 HFD `31 -> 32` accepted-pair log | `/home/gamer/research/private-results/asr10-hfd-dispatch-cpu-20261127/final-pair/single_31_to32/single_31_to32.log` | `cb9fc2482e6c83d3fcecf9ecf8dbf07e73894128506d77e092a9761113b89233` |
| Time-matched no-edit log | `/home/gamer/research/private-results/asr10-hfd-dispatch-cpu-20261127/final-pair/time_matched_no_edit/time_matched_no_edit.log` | `82c550da8cf7b39a67b7255baa14538f9c41f04f9eaa9f53849990f2dd53c169` |

The CPU log labels the HFD tap `HI FREQ DAMPING=31 -> 32` at 30.129 s. Selector-0A dispatch snapshots and host-call register/stack snapshots are in that same log. The trace source is the pre-existing `64d893f` recovery harness; no new emulator capture was performed.

Ghidra reproduction, using the private payload and the repository's range script:

```sh
/home/gamer/tools/ghidra/ghidra_12.1.4_PUBLIC/support/analyzeHeadless /tmp/asr10-hfd-handler-ghidra HFDHandler \
  -import /home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/os353-payload-private.bin \
  -loader BinaryLoader -loader-baseAddr 0xfff80000 -processor '68000:BE:32:default' -noanalysis \
  -scriptPath tools/ghidra_scripts \
  -postScript DumpTraceRange.java fff97a2c fff97a56
```

`tools/ghidra_scripts/DumpTraceRange.java` is a generic bounded disassembly helper; it reads no private files itself. Reproduction is local-only.

## Limits

- Only the captured `31 -> 32` adjacent transition is attributed here; do not extrapolate it to the legal 0–99 display range.
- The visible handler has status branches, but branch conditions cannot be shown to depend on the HFD raw byte.
- The helper implementations at `0xFFFF9xxx`/`0xFFFFAxxx` are not present in the imported payload, so internal reads, signedness, scaling and coefficient math remain unresolved.
- GPR `0x6C`'s observed one-step decrement is not evidence of a general transform.
- Selector 0x02's `7C/7D` pair is separately observed; not all later 7C/7D writes are assigned by this finding.
- The full original HFD register grouping, direction-dependent behavior and full-domain audio behavior remain open.
