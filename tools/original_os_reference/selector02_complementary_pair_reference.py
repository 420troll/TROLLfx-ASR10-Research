"""Executable reference for original OS selector 02's paired table lookup.

The handler zero-extends one raw byte, doubles it for the first word-table
offset, then uses 0xFE minus that offset for the complementary second word.
Each selected 16-bit table word is shifted left eight bits and sent to the
next streamed GPR destination. The known legal raw domain is 0..127.
"""
from __future__ import annotations

import argparse
import json
from collections.abc import Callable


def selector02_offsets(raw_byte: int) -> tuple[int, int]:
    """Return ordered byte offsets into the word table for legal raw states."""
    if not isinstance(raw_byte, int) or not 0 <= raw_byte <= 0x7F:
        raise ValueError("selector-02 raw value must be in the evidenced domain 0..127")
    first = raw_byte * 2
    return first, 0xFE - first


def selector02_pair(raw_byte: int, destinations: tuple[int, int],
                    read_word: Callable[[int], int]) -> tuple[tuple[int, int], tuple[int, int]]:
    """Read two 16-bit table words by byte offset and return ordered GPR writes."""
    if not isinstance(destinations, tuple) or len(destinations) != 2:
        raise ValueError("exactly two streamed destination bytes are required")
    if any(not isinstance(x, int) or not 0 <= x <= 0xFF for x in destinations):
        raise ValueError("destination bytes must be in 0..255")
    first_offset, second_offset = selector02_offsets(raw_byte)
    words = (read_word(first_offset), read_word(second_offset))
    if any(not isinstance(x, int) or not 0 <= x <= 0xFFFF for x in words):
        raise ValueError("table reader must return unsigned 16-bit words")
    return ((destinations[0], (words[0] << 8) & 0xFFFFFF),
            (destinations[1], (words[1] << 8) & 0xFFFFFF))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0))
    parser.add_argument("first_word", type=lambda s: int(s, 0))
    parser.add_argument("second_word", type=lambda s: int(s, 0))
    parser.add_argument("--destinations", nargs=2, type=lambda s: int(s, 0), default=(0x7C, 0x7D))
    args = parser.parse_args()
    try:
        offsets = selector02_offsets(args.raw)
        writes = selector02_pair(args.raw, tuple(args.destinations), lambda off: {
            offsets[0]: args.first_word, offsets[1]: args.second_word
        }[off])
    except (ValueError, KeyError) as exc:
        parser.error(str(exc))
    print(json.dumps({
        "selector": "02",
        "raw_byte": f"0x{args.raw:02X}",
        "table_byte_offsets": [f"0x{x:02X}" for x in offsets],
        "ordered_host_writes": [
            {"gpr": f"0x{gpr:02X}", "value24": f"0x{value:06X}"}
            for gpr, value in writes
        ],
        "classification": "bounded table-index transform; parameter meaning and coefficient semantics unclaimed",
    }, indent=2))


if __name__ == "__main__":
    main()
