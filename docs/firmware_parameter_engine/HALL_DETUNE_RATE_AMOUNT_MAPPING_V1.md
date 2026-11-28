# HALL detune rate and amount: recovered OS mappings

This incremental mapping covers HALL Variation 1 only. It decodes selector `0x0B` and `0x0C` from the correctly mapped interleaved boot ROM and correlates each with existing OS 3.53 dispatch/probe evidence. No new parameter sweep was run.

## Findings

| Parameter | Descriptor / state | Dispatch target | Original transformation | DSP destination |
|---|---|---|---|---|
| DETUNE RATE | A3 `0x02A50E`, raw `0..99`, state `0x02A6F2` (base `0x02A6EA + 8`) | selector `0x0B` → `0xFFF97A4E` | `GPR6A = BE_U16(0xFFF856D6 + 2*raw)` | GPR `0x6A` |
| DETUNE AMT | A3 `0x02A51A`, raw `0..127`, state `0x02A6F3` (base `0x02A6EA + 9`) | selector `0x0C` → `0xFFF97A66` | `GPR68 = sign_extend_i8(raw) * sign_extend_i16(0x0080)` | GPR `0x68` |

For DETUNE RATE, the firmware uses a 100-entry big-endian 16-bit lookup table at `0xFFF856D6`; every entry is included in the machine-readable JSON. Its values increase monotonically from `0x0027` through `0xA027`. The legal descriptor domain indexes exactly 100 words. Existing live evidence confirms raw `0x1A` returns `0x0873`, and raw `0x1B` returns `0x0937`, matching the table entries. That is a two-state runtime check, not a claim that all 100 runtime states were swept.

For DETUNE AMT, the callback sign-extends the raw byte, consumes target GPR byte `0x68` and signed multiplier word `0x0080` from its descriptor stream, multiplies, then calls the common host-write entry. The descriptor caps the legal raw state at `0x7F`, so legal values are nonnegative. Existing live probes confirm `0x0C → 0x000600` and `0x0D → 0x000680`; the initial OS CPU dispatch trace independently shows raw `0x0C`, multiplier `0x0080`, target `0x68`, and the resulting `0x000600` write.

These are exact OS-side transforms for the recovered descriptor paths. They do not establish that other variations or algorithms share the same descriptors, table or scaling. They also do not by themselves prove musical units or perceived audio response.

## Executed dispatch and code

In the existing Variation 1 pilot trace, the dispatch loop at PC `0x0071C2` reads its selector from descriptor `A3+8`, uses the table rooted at `0xFFFF8048`, and arrives at the two handler entries. The logged descriptors are `0B 6A 00 FF` for rate and `0C 68 00 80` for amount. For rate, the CPU memory trace records the read of state byte `0x02A6F2 = 0x1A`, table base `0xFFF856D6`, indexed word at `0xFFF8570A = 0x0873`, target byte `0x6A`, and host request/commit of `GPR 0x6A = 0x000873`. For amount, it records state byte `0x02A6F3 = 0x0C`, target byte `0x68`, multiplier word `0x0080`, and host request/commit of `GPR 0x68 = 0x000600`. The runtime reports that the committed values are consumed by ES5510 instructions.

Correct boot-ROM disassembly:

```text
FFF97A4E  moveq   #0,D2
FFF97A50  move.b  (A6),D2b
FFF97A52  movea.l #0xFFF856D6,A0
FFF97A58  add.w   D2w,D2w
FFF97A5A  move.w  (A0,D2w),D2w
FFF97A5E  move.b  (A2)+,D1b
FFF97A60  jsr     0xFFFF8030
FFF97A64  rts

FFF97A66  move.b  (A6),D2b
FFF97A68  ext.w   D2w
FFF97A6A  move.b  (A2)+,D1b
FFF97A6C  muls.w  (A2)+,D2
FFF97A6E  jsr     0xFFFF8030
FFF97A72  rts
```

The common `0xFFFF8030` host-write entry is corroborated by the existing runtime trace path and committed host-request/register-commit events. The selector handlers themselves are boot-ROM code, not code from the OS floppy payload.

## Evidence and limits

- Full mapping and provenance fields: [`HALL_DETUNE_RATE_AMOUNT_MAPPING_V1.json`](HALL_DETUNE_RATE_AMOUNT_MAPPING_V1.json).
- Boot-ROM image: private local file `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000`.
- DETUNE RATE table bytes: address `0xFFF856D6`, 200 bytes, SHA-256 `d0e783c5da7e386371220942f237b36235825783fb10dae456bdb114554f5d90`.
- Existing dispatch/CPU log: `/home/gamer/research/private-results/asr10-hall-eight-control-pilot-20261127/run-03/hall-eight-control-pilot.log`, SHA-256 `33318f16ce6d7bbac40751ac301853a9b7212ed9454771f025a73c623b177991`.
- Existing DETUNE RATE two-point probe: local v5 probe log, SHA-256 `8299a171016d76fd8db7326d83bf4d9431cf503795a5d4159005fa55d30ab7ab`.
- Existing DETUNE AMT two-point probe: local v5 probe log, SHA-256 `3c9c01183ed2df2f94dcce4bba95bf6bb5ece1122c35043ab29095f769b939e7`.

No private ROM, firmware, or raw capture payload is included. Earlier reports that imported the OS floppy payload at `0xFFF80000` do not validly attribute code at `0xFFF97xxx`; this report uses the interleaved boot ROM. Previously decoded PCs `0xFFF97998` and `0xFFF979CC` were rechecked against the correct boot-ROM image; their current disassembly is available in `/tmp/asr10-corrected-helper-caller-disasm.txt`. Any old source attribution for those PCs must cite the correct image and be reconciled against executed trace PCs before being treated as established.
