# Selector 09 ROOM DECAY output path

This report traces one ROM-14 SMALL ROOM Variation-1 DECAY DEFINITION step (26→27) and its reverse using the previously captured 12-byte operation record. It addresses how that operation produces GPR71/GPR72; it is not a full ROOM parameter mapping.

## Bounded path and calculation

The selector09 record is the same 12-byte body on both directions (SHA-256 `bdcbf57bbeccfec396605d1eff6e9a5fce4944609d9d8dc3dc9cbd27209b8c4f`). Its stub enters common program code at `0x02BB38`. The instruction trace shows:

- `0x02BB38`: `MOVE.B (A6),D2` reads the selected context byte. At display 26, the observed byte is `0x22`; after the up edit to 27 it is `0x23`.
- `0x02BB3A` calls `0x02BB40`, where `SWAP D2` moves the byte into bits 16–23.
- `0x02BB42` reads output GPR ID `0x71`; the helper at `0x02BB44` reaches the shared host-write preparation path.
- `0x02BB48` executes `NEG.L D2`; `0x02BB4A` reads output GPR ID `0x72`, then invokes the same helper.

For the two observed context bytes this yields:

| A6[0] | GPR71 | GPR72 after 24-bit host transfer |
|---:|---:|---:|
| `0x22` | `0x220000` | `0xDE0000` |
| `0x23` | `0x230000` | `0xDD0000` |

The bounded arithmetic is `GPR71 = x << 16` and `GPR72 = (-(x << 16)) & 0xFFFFFF` for these observed states. Runtime logs confirm both values are committed and first used at DSP PCs `0x06` and `0x07`. The shared host writer is a transport path; the value pair here is formed by the inline/common interpreter path.

This evidence favors a small arithmetic operation, not a coefficient lookup, for this exact selector09 stream. It establishes correlation between the selected context byte and the two output values for adjacent states only. It does not prove that `A6[0]` is a canonical raw parameter encoding across effects or variations, nor that this arithmetic applies to other selector09 records.

## Validation and private evidence

The private instruction traces are hash-bound in the JSON artifact. The trace at context `0x22` includes the `NEG.L` execution and second GPR path. A separate trace at context `0x23` records the incremented input, first output path, and the full ordered GPR/DSP values. The selector stream bytes and ROM remain private.

Run the focused verifier using those local traces:

```sh
python3 tools/firmware_parameter_engine/validate_selector09_room_decay_output_path.py \\
  --context22-log /home/gamer/research/private-results/asr10-selector09-room-calculation-trace-20261128/room-decay-26-27-targeted-instructions.log \\
  --context23-log /home/gamer/research/private-results/asr10-selector09-room-calculation-trace-20261128/room-decay-26-27-input23-complete-path.log
```

No new sweep or broad algorithm claim is included.
