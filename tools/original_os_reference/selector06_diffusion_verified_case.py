"""Strict one-case reference for the captured HALL selector-06 call.

This is deliberately a verified-case fixture, not a recovered formula. Only
raw byte 0x41 with the captured HALL target stream is accepted. It records the
six ordered host writes observed from the original handler direct call.
"""
from __future__ import annotations

import argparse
import json

RAW = 0x41
TARGETS = (0x07, 0x09, 0x0A, 0x0B, 0x0C, 0x14)
VALUES = (0x410000, 0xBF0000, 0x5EFDFF, 0x33CC00, 0xCC3400, 0x6B0A2A)


def selector06_verified_case(raw_byte: int, targets: tuple[int, ...] = TARGETS) -> tuple[tuple[int, int], ...]:
    """Return the exact ordered writes for the one directly verified input."""
    if raw_byte != RAW:
        raise ValueError("only raw 0x41 has a direct-call result in this evidence")
    if tuple(targets) != TARGETS:
        raise ValueError("target stream must match captured HALL selector-06 stream order")
    return tuple(zip(TARGETS, VALUES))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0))
    args = parser.parse_args()
    try:
        writes = selector06_verified_case(args.raw)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({
        "selector": "06",
        "handler": "0xFFF97982",
        "shared_emitter": "0xFFF97998",
        "raw_byte": f"0x{args.raw:02X}",
        "verified_case_only": True,
        "ordered_host_writes": [
            {"gpr": f"0x{target:02X}", "value24": f"0x{value:06X}"}
            for target, value in writes
        ],
        "limits": "One direct raw input; no formula, display mapping, full range or DSP first-use extrapolation.",
    }, indent=2))


if __name__ == "__main__":
    main()
