# HALL LOW FREQ DECAY signed display converter

The display conversion is now directly established from executed original OS code. The parameter's byte at `A6+1` (`0x02A6EE`) is interpreted as a signed 8-bit value. OS code at `0x004A2C` emits `+` or `-`; on the negative branch it applies `NEG.B`. Code at `0x004A4A` indexes a 129-byte OS ROM table at `0xFFF825A9` with that magnitude. The table yields the displayed magnitude from 0 through 99. The display is the signed table result.

Three short emulator paths bind raw state, executed instructions, table reads and emitted ASCII:

- `+7 -> +8` on Up: raw `09 -> 0A`; lookup index 10 returns 8.
- `+9 -> +8` on Down: raw `0C -> 0B`; lookup index 11 also returns 8.
- `-3 -> -4` on Down: raw `FC -> FB`; `NEG.B` turns `FB` into magnitude `05`; lookup index 5 returns 4, after the OS emits the minus sign.

The numeric formatting helper at `0xFFF8A772` divides the mapped magnitude by ten and the digit emission adds ASCII `0x30`; for these one digit examples, it writes the expected digit byte into the display buffer. This is generic decimal formatting after the LFD table lookup.

The 129 table entries were read from the local verified OS 3.53 ROM pair and are not copied into Git. The executable reference reads the local files, checks both ROM chip hashes and the extracted table hash, then maps raw bytes to displayed values. It also checks all 386 existing directional transitions and four separate path-start states; all 252 distinct arrival raw bytes match the captured OS table.

```bash
python3 tools/hall_lfd_reference.py --raw 0x0A
python3 tools/hall_lfd_reference.py --raw 0x0B
python3 tools/hall_lfd_reference.py --raw 0xFB
python3 tools/hall_lfd_reference.py --validate-observations
```

The first two commands both return `display=+8`; the third returns `display=-4`. The full observation validation is a focused T1 check. The display function is deterministic for a given raw byte. The editor's stepper is stateful, and the duplicate labels result from table collisions. This does not resolve the separate joint DECAY/LFD DSP coefficient calculation, and it is only evidenced for HALL Variation 1. See the machine record [HALL_LFD_SIGNED_DISPLAY_CONVERTER_V1.json](HALL_LFD_SIGNED_DISPLAY_CONVERTER_V1.json) for provenance, private trace paths and hashes.
