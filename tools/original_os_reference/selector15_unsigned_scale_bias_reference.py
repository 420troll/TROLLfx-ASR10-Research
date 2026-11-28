"""Strict executable reference for the single captured selector-15 tuple."""
from __future__ import annotations

import argparse
import json

_SUPPORTED = (0x19, 0x68, 0x01FC, 0x0000)
_MASK16 = 0xFFFF
_MASK32 = 0xFFFFFFFF
_MASK24 = 0xFFFFFF


def selector15_output(raw_byte: int, destination_byte: int,
                      scale_word: int, bias_word: int) -> dict[str, int]:
    """Run the captured FFF979F4 input tuple using exact 68k widths.

    Only raw=19, destination=68, scale=01FC, bias=0000 is runtime-backed.
    MULU.W produces 32 bits; LSR.L is logical; ADD.W/ADDQ.W affect only the
    low word; ASL.L wraps the full 32-bit register; the host uses low 24 bits.
    """
    if (raw_byte, destination_byte, scale_word, bias_word) != _SUPPORTED:
        raise ValueError("only captured tuple raw=19, dest=68, scale=01FC, bias=0000 is supported")

    d2_after_mulu = (raw_byte * scale_word) & _MASK32  # MOVEQ/MOVE.B then MULU.W
    d2_after_lsr = d2_after_mulu >> 7                  # LSR.L #7, logical shift
    d2_after_add = (d2_after_lsr & 0xFFFF0000) | (((d2_after_lsr & _MASK16) + bias_word) & _MASK16)
    d2_after_addq = (d2_after_add & 0xFFFF0000) | (((d2_after_add & _MASK16) + 1) & _MASK16)
    d2_after_asl = (d2_after_addq << 8) & _MASK32     # ASL.L #8
    return {
        "destination": destination_byte,
        "d2_after_mulu_w": d2_after_mulu,
        "d2_after_lsr_l": d2_after_lsr,
        "d2_after_add_w": d2_after_add,
        "d2_after_addq_w": d2_after_addq,
        "d2_after_asl_l": d2_after_asl,
        "host_value24": d2_after_asl & _MASK24,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0))
    parser.add_argument("destination", type=lambda s: int(s, 0))
    parser.add_argument("scale", type=lambda s: int(s, 0))
    parser.add_argument("bias", type=lambda s: int(s, 0))
    args = parser.parse_args()
    try:
        result = selector15_output(args.raw, args.destination, args.scale, args.bias)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({"selector": "15", "raw_byte": f"0x{args.raw:02X}",
                      "destination_gpr": f"0x{args.destination:02X}",
                      "scale_word": f"0x{args.scale:04X}",
                      "bias_word": f"0x{args.bias:04X}",
                      **{k: f"0x{v:08X}" for k, v in result.items() if k != "destination"},
                      "classification": "single captured tuple only; bias and field semantics unresolved"}))


if __name__ == "__main__":
    main()
