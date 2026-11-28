"""Local oracle for original OS selector 17's ROM-table pair lookup.

The oracle accepts only the hash-verified interleaved OS 3.53 image and checks
the table's own hash before reading it. ROM/table bytes remain local and are
never emitted or copied into repository artifacts.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

EXPECTED_ROM_SHA256 = "fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf"
EXPECTED_TABLE_SHA256 = "fb9b4a640c185c4f5be2d43f4e12d840603c5a4b2322f8fb23142a65bda94cbf"
TABLE_FILE_OFFSET = 0x3AA02
TABLE_BYTES = 0x100
TABLE_BASE_ADDRESS = 0xFFFBAA02


def selector17_offsets(raw_byte: int) -> tuple[int, int]:
    """Return in-table byte offsets for an 8-bit input in the table domain.

    The implemented lookup is valid for raw 0..127. This range is the address-
    safe table index domain, not a claim about any descriptor's legal values.
    """
    if not isinstance(raw_byte, int) or not 0 <= raw_byte <= 0x7F:
        raise ValueError("raw byte must be 0..127 for both lookup indices to remain inside this table")
    first = raw_byte * 2
    return first, 0xFE - first


def read_verified_table(rom_path: str | Path) -> tuple[bytes, str]:
    """Verify image and extracted table hashes before returning the 256 bytes."""
    data = Path(rom_path).read_bytes()
    image_hash = hashlib.sha256(data).hexdigest()
    if image_hash != EXPECTED_ROM_SHA256:
        raise ValueError(f"unrecognized OS image SHA-256: {image_hash}")
    end = TABLE_FILE_OFFSET + TABLE_BYTES
    if len(data) < end:
        raise ValueError("OS image is too short to contain the selector-17 table")
    table = data[TABLE_FILE_OFFSET:end]
    table_hash = hashlib.sha256(table).hexdigest()
    if table_hash != EXPECTED_TABLE_SHA256:
        raise ValueError(f"selector-17 table SHA-256 mismatch: {table_hash}")
    return table, image_hash


def selector17_pair(table: bytes, raw_byte: int,
                    destinations: tuple[int, int]) -> tuple[tuple[int, int], tuple[int, int]]:
    """Return ordered streamed (GPR, low-24-bit payload) writes."""
    if len(table) != TABLE_BYTES:
        raise ValueError("selector-17 table must contain exactly 256 bytes")
    if not isinstance(destinations, tuple) or len(destinations) != 2:
        raise ValueError("exactly two destination bytes are required")
    if any(not isinstance(x, int) or not 0 <= x <= 0xFF for x in destinations):
        raise ValueError("destination bytes must be in 0..255")
    first_offset, second_offset = selector17_offsets(raw_byte)
    first_word = int.from_bytes(table[first_offset:first_offset + 2], "big")
    second_word = int.from_bytes(table[second_offset:second_offset + 2], "big")
    return ((destinations[0], (first_word << 8) & 0xFFFFFF),
            (destinations[1], (second_word << 8) & 0xFFFFFF))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, help="local verified interleaved OS 3.53 image")
    parser.add_argument("raw", type=lambda s: int(s, 0))
    parser.add_argument("destination_1", type=lambda s: int(s, 0))
    parser.add_argument("destination_2", type=lambda s: int(s, 0))
    args = parser.parse_args()
    try:
        table, image_hash = read_verified_table(args.rom)
        offsets = selector17_offsets(args.raw)
        writes = selector17_pair(table, args.raw, (args.destination_1, args.destination_2))
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    words = [int.from_bytes(table[offset:offset + 2], "big") for offset in offsets]
    print(json.dumps({
        "selector": "17",
        "raw_byte": f"0x{args.raw:02X}",
        "verified_rom_sha256": image_hash,
        "verified_table_sha256": EXPECTED_TABLE_SHA256,
        "table_base_address": f"0x{TABLE_BASE_ADDRESS:08X}",
        "table_byte_offsets": [f"0x{x:02X}" for x in offsets],
        "table_words": [f"0x{x:04X}" for x in words],
        "ordered_host_writes": [
            {"gpr": f"0x{gpr:02X}", "value24": f"0x{value:06X}"}
            for gpr, value in writes
        ],
        "raw_domain_note": "0..127 keeps both indices within the table; this does not establish descriptor legality",
    }, indent=2))


if __name__ == "__main__":
    main()
