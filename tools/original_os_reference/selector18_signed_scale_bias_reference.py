"""Evidence-bounded reference for selector 18's one captured signed-scale tuple."""
from __future__ import annotations

import argparse
import json

_SUPPORTED = (0x015E, 0x0B, 0x0000)
_MASK16 = 0xFFFF
_MASK32 = 0xFFFFFFFF
_MASK24 = 0xFFFFFF


def selector18_output(raw_word: int, destination_byte: int,
                      bias_word: int) -> dict[str, int]:
    """Apply the actual MULS.W / ADD.W / ADDQ.W / ASL.L pipeline.

    The public reference intentionally accepts only the single captured
    (raw=015E, destination=0B, bias=0000) tuple. The decoded 68000 handler is
    signed and width-specific, but no additional input point is evidenced.
    """
    if (raw_word, destination_byte, bias_word) != _SUPPORTED:
        raise ValueError("only captured tuple raw=0x015E, destination=0x0B, bias=0x0000 is supported")

    signed_raw = raw_word if raw_word < 0x8000 else raw_word - 0x10000
    d2_after_muls = (signed_raw * 0x002C) & _MASK32
    # ADD.W and ADDQ.W update only the low D2 word; no carry reaches high word.
    d2_after_addw = (d2_after_muls & 0xFFFF0000) | (((d2_after_muls & _MASK16) + bias_word) & _MASK16)
    d2_after_addqw = (d2_after_addw & 0xFFFF0000) | (((d2_after_addw & _MASK16) + 1) & _MASK16)
    d2_after_asl = (d2_after_addqw << 8) & _MASK32
    return {
        "destination": destination_byte,
        "d2_after_muls_w": d2_after_muls,
        "d2_after_add_w": d2_after_addw,
        "d2_after_addq_w": d2_after_addqw,
        "d2_after_asl_l": d2_after_asl,
        "host_value24": d2_after_asl & _MASK24,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0))
    parser.add_argument("destination", type=lambda s: int(s, 0))
    parser.add_argument("bias", type=lambda s: int(s, 0))
    args = parser.parse_args()
    try:
        result = selector18_output(args.raw, args.destination, args.bias)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({"selector": "18", "raw_word": f"0x{args.raw:04X}",
                      "destination_gpr": f"0x{args.destination:02X}",
                      "bias_word": f"0x{args.bias:04X}",
                      **{k: f"0x{v:08X}" for k, v in result.items() if k != "destination"},
                      "classification": "single captured tuple only; field meaning and input domain unverified"}))


if __name__ == "__main__":
    main()
