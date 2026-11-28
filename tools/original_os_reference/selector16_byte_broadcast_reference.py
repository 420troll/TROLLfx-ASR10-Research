"""Executable reference for original OS selector 16's repeated-byte emitter."""
from __future__ import annotations

import argparse
import json

_MASK32 = 0xFFFFFFFF
_MASK24 = 0xFFFFFF


def selector16_output(raw_byte: int, destination_byte: int,
                      initial_d2: int = 0) -> tuple[int, int]:
    """Execute the captured 68000 byte/long sequence and return (GPR, low24).

    Repeats MOVE.B raw,D2; ASL.L #8,D2; MOVE.B raw,D2, then consumes the
    streamed destination byte. The actual handler shifts between its first
    and second byte writes and again between the second and third.
    """
    if not isinstance(raw_byte, int) or not 0 <= raw_byte <= 0xFF:
        raise ValueError("raw byte must be in 0..255")
    if not isinstance(destination_byte, int) or not 0 <= destination_byte <= 0xFF:
        raise ValueError("destination byte must be in 0..255")
    if not isinstance(initial_d2, int) or not 0 <= initial_d2 <= _MASK32:
        raise ValueError("initial D2 must be a 32-bit unsigned value")

    d2 = initial_d2
    d2 = (d2 & 0xFFFFFF00) | raw_byte      # MOVE.B (A6),D2
    d2 = (d2 << 8) & _MASK32               # ASL.L #8,D2
    d2 = (d2 & 0xFFFFFF00) | raw_byte      # MOVE.B (A6),D2
    d2 = (d2 << 8) & _MASK32               # ASL.L #8,D2
    d2 = (d2 & 0xFFFFFF00) | raw_byte      # MOVE.B (A6),D2
    return destination_byte, d2 & _MASK24  # host helper consumes low 24 bits


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0), help="unsigned input byte")
    parser.add_argument("destination", type=lambda s: int(s, 0), help="streamed one-byte GPR index")
    args = parser.parse_args()
    try:
        destination, value = selector16_output(args.raw, args.destination)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({"selector": "16", "raw_byte": f"0x{args.raw:02X}",
                      "destination_gpr": f"0x{destination:02X}",
                      "host_value24": f"0x{value:06X}",
                      "classification": "unsigned byte broadcast; legal range and field semantics unverified"}))


if __name__ == "__main__":
    main()
