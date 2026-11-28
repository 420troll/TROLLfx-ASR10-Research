"""Bounded executable reference for original OS selector 0E.

Only raw 0x32 is supported because it is the one runtime-correlated sample in
the handoff. The active branch uses a caller-supplied table-word reader; the
zero branch returns zero values and does not read the table. This is not a
parameter/display or audio model.
"""
from __future__ import annotations

import argparse
import json
from collections.abc import Callable

_WORD_MASK = 0xFFFF
_VALUE_MASK = 0xFFFFFF
_SUPPORTED_RAW = 0x32
_CAPTURED_WORDS = {0x64: 0x5A00, 0x9A: 0x7FFF}


def selector0e_reference(flag_byte: int, raw_byte: int,
                          read_table_word: Callable[[int], int]) -> tuple[int, int]:
    """Return selector-0E outputs for the evidence-bounded ROOM raw 0x32.

    For a nonzero flag, word indices are 2*r and 0xFE-2*r. Each unsigned
    word is shifted left by 8 in operation order. For a zero flag, two zeros
    are emitted through the host helper without reading the table.
    """
    if not isinstance(flag_byte, int) or not 0 <= flag_byte <= 0xFF:
        raise ValueError("flag byte must be in 0..255")
    if raw_byte != _SUPPORTED_RAW:
        raise ValueError("only the captured selector-0E raw byte 0x32 is supported")
    if flag_byte == 0:
        return (0, 0)
    first_index = 2 * raw_byte
    second_index = 0xFE - first_index
    first_word = read_table_word(first_index) & _WORD_MASK
    second_word = read_table_word(second_index) & _WORD_MASK
    return ((first_word << 8) & _VALUE_MASK,
            (second_word << 8) & _VALUE_MASK)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("zero", "active"),
                        help="captured synthetic zero branch or runtime-correlated active branch")
    args = parser.parse_args()
    outputs = selector0e_reference(0x00 if args.mode == "zero" else 0xFF,
                                   0x32, _CAPTURED_WORDS.__getitem__)
    print(json.dumps({"selector": "0E", "mode": args.mode, "raw_byte": "0x32",
                      "gpr_order": ["7A", "7B"],
                      "values24": [f"0x{x:06X}" for x in outputs],
                      "classification": "one input sample; not a field or DSP/audio model"}))


if __name__ == "__main__":
    main()
