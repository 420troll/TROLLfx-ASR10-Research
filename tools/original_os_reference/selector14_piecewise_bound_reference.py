"""Executable instruction-width reference for selector 14's byte bound/clamp."""
from __future__ import annotations

import argparse
import json

_MASK16 = 0xFFFF
_MASK32 = 0xFFFFFFFF
_MASK24 = 0xFFFFFF


def _signed16(value: int) -> int:
    value &= _MASK16
    return value - 0x10000 if value & 0x8000 else value


def selector14_output(candidate_byte: int, bound_input_byte: int,
                      destination_byte: int) -> dict[str, int]:
    """Execute FFF97B10 for byte-sized handler inputs, preserving 68k widths.

    The bound calculation and candidate comparison use 16-bit D0/D2 words;
    BLE is a signed condition. MULU.W then treats the selected D2 word as
    unsigned and yields a 32-bit product. The host writer takes its low 24 bits.
    """
    for name, value in (("candidate", candidate_byte), ("bound input", bound_input_byte),
                        ("destination", destination_byte)):
        if not isinstance(value, int) or not 0 <= value <= 0xFF:
            raise ValueError(f"{name} byte must be in 0..255")

    # MOVEQ #0,D0; MOVE.B (A6+1),D0; SUB.W #$40,D0
    d0 = (bound_input_byte - 0x40) & _MASK16
    # BPL: branch when 16-bit result is nonnegative.
    if _signed16(d0) < 0:
        d0 = (-d0) & _MASK16             # NEG.W below 64
    else:
        d0 = (d0 + 1) & _MASK16          # ADDQ.W #1 for 64 and above
    d0 = (d0 + d0) & _MASK16             # ADD.W D0,D0
    d0 = (-d0) & _MASK16                 # NEG.W D0
    d0 = (d0 + 0x0080) & _MASK16         # ADD.W #$80,D0

    d2 = candidate_byte                  # MOVEQ #0,D2; MOVE.B candidate,D2b
    # CMP.W D0,D2 followed by BLE uses signed D2 <= signed D0.
    if _signed16(d2) > _signed16(d0):
        d2 = d0                           # MOVE.W D0,D2; high word remains 0
    selected_word = d2 & _MASK16
    product = (selected_word * 0x0202) & _MASK32  # MULU.W -> full 32-bit D2
    return {
        "destination": destination_byte,
        "bound_word": d0,
        "bound_signed": _signed16(d0),
        "selected_word": selected_word,
        "selected_signed": _signed16(selected_word),
        "product32": product,
        "host_value24": product & _MASK24,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("candidate", type=lambda s: int(s, 0))
    parser.add_argument("bound_input", type=lambda s: int(s, 0))
    parser.add_argument("destination", type=lambda s: int(s, 0))
    args = parser.parse_args()
    try:
        result = selector14_output(args.candidate, args.bound_input, args.destination)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({"selector": "14", "candidate": f"0x{args.candidate:02X}",
                      "bound_input": f"0x{args.bound_input:02X}",
                      "destination_gpr": f"0x{args.destination:02X}",
                      **{k: f"0x{v:08X}" for k, v in result.items() if k != "destination"},
                      "classification": "byte handler inputs modeled; legal parameter state range unverified"}))


if __name__ == "__main__":
    main()
