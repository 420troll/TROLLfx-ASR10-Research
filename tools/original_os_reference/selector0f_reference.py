"""Evidence-bounded executable reference for original OS selector 0F.

Only raw byte 0x00 is covered: this is the single existing runtime sample.
The reference accepts the observed table words so it does not embed or imply
the full proprietary ROM table. It is a handler/output model, not a named
parameter, display, DSP-use, or audio model.
"""
from __future__ import annotations

import argparse
import json
from collections.abc import Callable

_RAW = 0x00
_MASK16 = 0xFFFF
_MASK24 = 0xFFFFFF


def selector0f_reference(flag_byte: int, raw_byte: int,
                          read_table_word: Callable[[int], int]) -> tuple[int, int]:
    """Return the two selector-0F outputs for the captured raw-zero point.

    Active branch table offsets are 2*r and 0xFE-2*r, with each unsigned
    word shifted left eight bits. The zero branch performs no table reads and
    emits two zero values through the operation stream.
    """
    if not isinstance(flag_byte, int) or not 0 <= flag_byte <= 0xFF:
        raise ValueError("flag byte must be in 0..255")
    if raw_byte != _RAW:
        raise ValueError("only the captured selector-0F raw byte 0x00 is supported")
    if flag_byte == 0:
        return (0, 0)
    first_index = 2 * raw_byte
    second_index = 0xFE - first_index
    first = read_table_word(first_index) & _MASK16
    second = read_table_word(second_index) & _MASK16
    return ((first << 8) & _MASK24, (second << 8) & _MASK24)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("zero", "active"))
    args = parser.parse_args()
    table = {0x00: 0x0000, 0xFE: 0x7FFF}
    outputs = selector0f_reference(0 if args.mode == "zero" else 0xFF,
                                   0x00, table.__getitem__)
    print(json.dumps({"selector": "0F", "mode": args.mode,
                      "raw_byte": "0x00", "gpr_order": ["78", "79"],
                      "values24": [f"0x{x:06X}" for x in outputs],
                      "classification": "single runtime raw point; no field/audio claim"}))


if __name__ == "__main__":
    main()
