"""Executable original OS selector-08 masked complementary lookup.

The firmware handler consumes an unsigned byte and masks the resulting table
byte offset to an even value. All 256 possible A6 byte inputs map within the
128-entry table, although the legal parameter raw domain is not known. This
models the handler only; names, display mapping, and field causality are out of
scope.
"""
from __future__ import annotations

import argparse
import json
from collections.abc import Callable

_MASK16 = 0xFFFF
_MASK24 = 0xFFFFFF


def selector08_indices(raw_byte: int) -> tuple[int, int]:
    """Return complementary even byte offsets for any unsigned A6 byte."""
    if not isinstance(raw_byte, int) or not 0 <= raw_byte <= 0xFF:
        raise ValueError("raw byte must be in 0..255")
    first = (raw_byte + 0x80) & 0x00FE
    return first, 0x00FE - first


def selector08_reference(raw_byte: int,
                         read_table_word_at_byte_offset: Callable[[int], int]
                         ) -> tuple[int, int]:
    """Return the two Q23 host outputs using a caller-supplied table reader.

    The callback receives byte offsets from table base FFFBAA02. The firmware
    reads two big-endian words and shifts each left eight bits.
    """
    first_offset, second_offset = selector08_indices(raw_byte)
    first = read_table_word_at_byte_offset(first_offset) & _MASK16
    second = read_table_word_at_byte_offset(second_offset) & _MASK16
    return ((first << 8) & _MASK24, (second << 8) & _MASK24)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda x: int(x, 0), help="unsigned byte, e.g. 0x00")
    args = parser.parse_args()
    # The small table excerpt contains only the exact transaction's two words.
    sample = {0x80: 0x5B11, 0x7E: 0x59F2}
    try:
        outputs = selector08_reference(args.raw, sample.__getitem__)
    except KeyError as exc:
        parser.error(f"the embedded evidence excerpt only covers offsets 0x80 and 0x7E; missing {exc}")
    print(json.dumps({"selector": "08", "raw_byte": f"0x{args.raw:02X}",
                      "byte_offsets": [f"0x{x:02X}" for x in selector08_indices(args.raw)],
                      "gpr_order": ["08", "00"],
                      "values24": [f"0x{x:06X}" for x in outputs],
                      "classification": "selector math covers byte inputs; embedded table excerpt covers raw 0 only"}))


if __name__ == "__main__":
    main()
