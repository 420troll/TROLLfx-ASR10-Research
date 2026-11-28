"""Executable reference for original OS selector 01's raw-byte Q23 emitter.

Boot-ROM code clears D2, loads one unsigned byte from A6, swaps the 16-bit
halves of D2, consumes one destination byte from A2, and calls the host writer.
The static transform covers byte inputs; it does not identify a parameter's
legal range or meaning.
"""
from __future__ import annotations

import argparse
import json


def selector01_output(raw_byte: int, destination_byte: int) -> tuple[int, int]:
    """Return (destination GPR, low-24-bit host value) for the selector-01 body."""
    if not isinstance(raw_byte, int) or not 0 <= raw_byte <= 0xFF:
        raise ValueError("raw byte must be in 0..255")
    if not isinstance(destination_byte, int) or not 0 <= destination_byte <= 0xFF:
        raise ValueError("destination byte must be in 0..255")
    # MOVEQ #0,D2; MOVE.B (A6),D2; SWAP D2. D2 begins zeroed, so the byte
    # moves to bits 16..23 with all other bits clear. Host helper takes low 24.
    d2 = raw_byte << 16
    return destination_byte, d2 & 0xFFFFFF


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0), help="unsigned byte, e.g. 0x9D")
    parser.add_argument("destination", type=lambda s: int(s, 0), help="one-byte streamed GPR index")
    args = parser.parse_args()
    try:
        destination, value = selector01_output(args.raw, args.destination)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({"selector": "01", "raw_byte": f"0x{args.raw:02X}",
                      "destination_gpr": f"0x{destination:02X}",
                      "host_value24": f"0x{value:06X}",
                      "classification": "static byte transform; legal parameter range and field meaning unverified"}))


if __name__ == "__main__":
    main()
