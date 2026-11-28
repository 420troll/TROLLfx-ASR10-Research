"""Strict executable reference for selector 0D's captured offset-scale tuple."""
from __future__ import annotations

import argparse
import json

_SUPPORTED = (0x18, 0x90, 0x07F7)
_MASK16 = 0xFFFF
_MASK32 = 0xFFFFFFFF
_MASK24 = 0xFFFFFF


def selector0d_output(raw_byte: int, destination_byte: int,
                      multiplier_word: int) -> dict[str, int]:
    """Run captured FFF97A74 sample with exact 68000 widths and signedness.

    The raw byte is zero-extended, ADDQ.W #8 affects D2's low word, MULS.W
    treats that low word and the stream multiplier as signed 16-bit values,
    and ASR.L #5 is a 32-bit arithmetic shift. Only one runtime tuple is
    currently evidence-backed.
    """
    if (raw_byte, destination_byte, multiplier_word) != _SUPPORTED:
        raise ValueError("only captured tuple raw=18, destination=90, multiplier=07F7 is supported")

    d2 = raw_byte                            # MOVEQ #0,D2; MOVE.B (A6),D2
    d2 = (d2 + 8) & _MASK16                 # ADDQ.W #8,D2
    signed_left = d2 if d2 < 0x8000 else d2 - 0x10000
    signed_multiplier = multiplier_word if multiplier_word < 0x8000 else multiplier_word - 0x10000
    product = (signed_left * signed_multiplier) & _MASK32  # MULS.W -> long D2
    signed_product = product if product < 0x80000000 else product - 0x100000000
    shifted_signed = signed_product >> 5               # ASR.L arithmetic shift
    shifted = shifted_signed & _MASK32
    return {
        "destination": destination_byte,
        "d2_after_addq_w": d2,
        "signed_multiplier": signed_multiplier,
        "product32": product,
        "after_asr_l": shifted,
        "host_value24": shifted & _MASK24,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0))
    parser.add_argument("destination", type=lambda s: int(s, 0))
    parser.add_argument("multiplier", type=lambda s: int(s, 0))
    args = parser.parse_args()
    try:
        result = selector0d_output(args.raw, args.destination, args.multiplier)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({"selector": "0D", "raw_byte": f"0x{args.raw:02X}",
                      "destination_gpr": f"0x{args.destination:02X}",
                      "multiplier_word": f"0x{args.multiplier:04X}",
                      **{k: f"0x{v:08X}" for k, v in result.items() if k != "destination"},
                      "classification": "single positive multiplier sample only; field/range semantics unresolved"}))


if __name__ == "__main__":
    main()
