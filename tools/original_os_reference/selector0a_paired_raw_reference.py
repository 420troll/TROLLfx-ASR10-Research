"""Executable byte-level reference for original OS selector 0A.

The decoded 68000 body zeroes D2, loads an unsigned state byte, swaps it into
bits 16..23, emits it to the first streamed GPR, then negates that longword
and adds 0x7FFFFF before emitting the second streamed GPR. Host payloads are
the low 24 bits. Legal descriptor raw values are 0..0x7f; byte arithmetic is
modeled for 0..0xff to preserve the instruction semantics beyond that domain.
"""
from __future__ import annotations

import argparse
import json


def selector0a_pair(raw_byte: int, first_destination: int, second_destination: int) -> tuple[tuple[int, int], tuple[int, int]]:
    """Return the ordered pair of (GPR, 24-bit payload) writes."""
    for label, value in (("raw byte", raw_byte), ("first destination", first_destination),
                         ("second destination", second_destination)):
        if not isinstance(value, int) or not 0 <= value <= 0xFF:
            raise ValueError(f"{label} must be in 0..255")

    # MOVEQ #0,D2; MOVE.B (A6),D2b; SWAP D2
    d2 = (raw_byte << 16) & 0xFFFFFFFF
    first = (first_destination, d2 & 0xFFFFFF)

    # NEG.L D2; ADD.L #0x7FFFFF,D2. Preserve 68000 longword wrap,
    # then model the host writer's 24-bit GPR payload.
    d2 = (-d2) & 0xFFFFFFFF
    d2 = (d2 + 0x7FFFFF) & 0xFFFFFFFF
    second = (second_destination, d2 & 0xFFFFFF)
    return first, second


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0))
    parser.add_argument("first_destination", type=lambda s: int(s, 0))
    parser.add_argument("second_destination", type=lambda s: int(s, 0))
    args = parser.parse_args()
    try:
        writes = selector0a_pair(args.raw, args.first_destination, args.second_destination)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({
        "selector": "0A",
        "raw_byte": f"0x{args.raw:02X}",
        "ordered_host_writes": [
            {"gpr": f"0x{gpr:02X}", "value24": f"0x{value:06X}"}
            for gpr, value in writes
        ],
        "legal_descriptor_raw_domain": "0x00..0x7F",
        "classification": "decoded byte transform; display mapping and DSP coefficient semantics are outside scope",
    }, indent=2))


if __name__ == "__main__":
    main()
