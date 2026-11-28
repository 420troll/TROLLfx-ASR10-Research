# Original OS selector 01 entry at FFF9787C: raw-byte Q23 emitter

## Finding

The entry at `FFF9787C` is a generic representation transform, not an effect-specific calculator and not an indirect dispatch. It reads the unsigned byte at `A6`, moves that byte into the high byte of a 24-bit host value by swapping the cleared data register, reads one destination register number from `(A2)+`, and calls the shared host-write helper. The exact transform is `output = raw_byte << 16`. It performs no lookup, interpolation, clamp, sign extension, or multi-register write at this entry.

This establishes the handler's transform, not the musical meaning or legal raw-state range of any parameter using selector 01. Adjacent entry points beginning at `FFF9788A`, `FFF9789C`, and `FFF978B0` implement different operations and must not be merged into this selector-01 conclusion.

## Correct firmware provenance and disassembly

Static decoding used the OS 3.53 interleaved boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000`. Ghidra 12.1.4 imported this exact image using `BinaryLoader`, processor `68000:BE:32:default`, and base `0xFFF80000`.

The entry body `FFF9787C..FFF97888` (12 bytes) hashes to `1d770ecb9e18fa41a17772cd75958c95f684f4c822547499ecf5184b98f84eee`:

```text
FFF9787C  MOVEQ   #0,D2
FFF9787E  MOVE.B  (A6),D2b
FFF97880  SWAP    D2
FFF97882  MOVE.B  (A2)+,D1b
FFF97884  JSR     FFFF8030
FFF97888  RTS
```

`MOVEQ` clears all 32 bits, `MOVE.B` loads the raw byte without sign extension, and `SWAP` places the byte in bits 16–23. The shared helper receives that value and the one destination byte supplied by the FxESP stream.

## Existing runtime corroboration

The existing slot-40 Variation-1 transaction capture is `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-b-scaled-v1/slot-40/slot-40-variation-1-transactions.json`, SHA-256 `8aa4db368a5c2a100875c6650dd0be503ee6a12e9b861e7318965cd7165f3c2c`.

In transaction 1, the panel action is labeled `BUS1 MIX` and moves display 73 to 74. The temporally correlated selector invocation reports `A3+8=018900FF`, selector `01`, handler `FFF9787C`, `A6=0x02B90D`, and the trace reads `RAM[0x02B90D]=0x9D`. `(A2)+` supplies destination `0x89`; the host request asks for GPR `0x89=0x9D0000`, which is committed and consumed by the DSP with the same value. A following captured transition reads raw byte `0x9E` and requests `GPR 0x89=0x9E0000`; the value is likewise committed and used. A later reverse transition returns `0x9D0000`.

The panel/trace join is temporal correlation as stated by the source artifact; it does not by itself prove every nearby event was caused by that UI action. The selector instruction path, raw byte read, streamed destination, host request, commit, and DSP use do directly corroborate the transform for raw values `0x9D` and `0x9E`.

## Applicability and limits

Coordinator triage reports selector `0x01` across 28 effects, 41 field labels, and 181 writes. This is evidence that the entry is reused, not that those fields share display semantics or legal ranges. The available code proves the byte-to-Q23-style packing operation for any byte reaching this entry. It does not prove how the original OS derives each byte, whether upstream code clamps it, or whether every effect applies the output identically. No new capture or sweep was run.

The machine-readable handoff records the source paths, hashes, representative inputs and outputs, and limits.
