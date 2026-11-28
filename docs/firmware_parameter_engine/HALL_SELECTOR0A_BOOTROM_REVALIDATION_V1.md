# HALL selector 0A revalidation against the original boot ROM

This note supersedes the static-code transcription in `HALL_HFD_SELECTOR0A_HANDLER_V1`. Its captured runtime facts are retained; its floppy-payload-as-runtime-code attribution is invalid. The correct code image is the private interleaved boot ROM at `0xFFF80000`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`.

## Correct selector 0A transformation

The original OS 3.53 selector handler at `0xFFF97A2C` contains the calculations directly. The first output writes the zero-extended raw state byte in the high byte; the second writes its complement against `0x7FFFFF`:

```text
raw = unsigned(RAM[A6])
first  = raw << 16
second = 0x7FFFFF - first
write(first,  RAM[A2++])
write(second, RAM[A2++])
```

The handler consumes two GPR target bytes from its operation stream in order. This is a generic two-target coefficient pair calculation for the legal raw domain `0x00..0x7F`, not an HFD-only helper call. It establishes the raw-state-to-register transform. It does not establish LCD display-to-raw conversion.

```text
FFF97A2C  MOVEQ #0,D2
FFF97A2E  MOVE.B (A6),D2b
FFF97A30  SWAP D2
FFF97A32  MOVE.B (A2)+,D1b
FFF97A34  JSR 0xFFFF8030   ; return PC FFF97A38
FFF97A38  MOVEQ #0,D2
FFF97A3A  MOVE.B (A6),D2b
FFF97A3C  SWAP D2
FFF97A3E  NEG.L D2
FFF97A40  ADD.L #0x7FFFFF,D2
FFF97A46  MOVE.B (A2)+,D1b
FFF97A48  JSR 0xFFFF8030   ; return PC FFF97A4C
FFF97A4C  RTS
```

The exact 32-byte handler region (`FFF97A2C..FFF97A4B`) SHA-256 is `398344e1104b46d83c27bc450d01c71562b8d087fdf06159d73fe0800d1431f7`.

## Runtime operation mappings

| Parameter | A6 raw byte | Operation stream targets | Runtime sample | Committed values and DSP use |
|---|---:|---|---|---|
| HI FREQ DAMPING | `0x02A6F0` | `0A 6D 6C 00` → GPR `6D`, then `6C` | Display 31→32, raw `28→29` | `6D=290000`, then `6C=56FFFF`; both committed and subsequently read by ES5510 instructions. Reverse edit restores `6D=280000`, `6C=57FFFF`. |
| HI FREQ BANDWIDTH | `0x02A6F1` | `0A 02 00 00` → GPR `02`, then `00` | Display 86→87, raw `70→6F` | `02=700000`, then `00=0FFFFF`; both committed and subsequently read by ES5510 instructions. Reverse edit restores `02=6F0000`, `00=10FFFF`. |

The samples independently match the static formula. They do not establish the full display-to-raw mapping: the HFD pair is raw `0x28/0x29` for display `31/32`, while the cited bandwidth pair is raw `0x70/0x6F` for display `86/87`. Each parameter has a different state byte and distinct GPR targets even though both dispatch through selector `0x0A`.

## GPR 0x7C/0x7D are not selector-0A targets

The HFD matched trace also contains repeated `0x7C/0x7D` writes. They are not emitted by selector `0x0A`:

- HFD's selector stream is `0A 6D 6C 00`; the selector-0A handler reads two targets and writes only `0x6D`, then `0x6C`.
- The separate `0x7C/0x7D` host snapshots return from `0xFFF9790E` and `0xFFF97920`. Their sampled A2 operation bytes include `02 7C 7D`.
- Correct boot-ROM code at `0xFFF978F4` is the selector-`0x02` table-pair handler. Its call returns match those two snapshots. This callback writes its own two stream-selected targets, `0x7C` then `0x7D`.

Thus those 7C/7D snapshots belong to the selector-02 callback/stream context present in the HFD run. The instrumentation field `a3p8=0A6D6C00` in those later host snapshots is stale and does not supersede their callback return PCs and A2 stream bytes. This attribution is scoped to these observed calls; it does not generalize every use of GPRs 7C/7D.

## Evidence provenance and limits

- Correct code image: `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 above, mapped at `0xFFF80000`.
- Runtime OS trace, all eight HALL controls: `/home/gamer/research/private-results/asr10-hall-eight-control-pilot-20261127/run-03/hall-eight-control-pilot.log`, SHA-256 `33318f16ce6d7bbac40751ac301853a9b7212ed9454771f025a73c623b177991`; structured report SHA-256 `b1422d0d4809a84d8785c8a4ad413e7b4d411cd6ddfbb028868d0ce6fa3cda6e`.
- HFD CPU dispatch trace: `/home/gamer/research/private-results/asr10-hfd-dispatch-cpu-20261127/final-pair/single_31_to32/single_31_to32.log`, SHA-256 `cb9fc2482e6c83d3fcecf9ecf8dbf07e73894128506d77e092a9761113b89233`.
- Descriptor and all-50 invocation fingerprint report: local Pass B report, SHA-256 `0a3a7021acf44151b45cb9d6bfdf876a18f970700d419d2d71f3071249a88a06`.
- Machine-readable samples, full instruction list, code-region hashes and all evidence paths are in [the JSON handoff](HALL_SELECTOR0A_BOOTROM_REVALIDATION_V1.json).

No new emulator capture or parameter sweep was performed. The decoded transform covers raw state `0..127` statically. The cited runtime operations cover only adjacent samples; complete display conversion, units, and original audio fidelity remain separate questions. Neither this mapping nor the runtime trace demonstrates that production VST integration is complete.
