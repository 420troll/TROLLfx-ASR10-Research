"""Evidence-bounded executable reference for the captured HALL selector-07 streams.

The arithmetic follows the 68000 word/long operations exactly, but the public
reference intentionally accepts only raw words 0x001E/0x001F and the two
captured destination/offset triples. It is not a full 0..500 parameter model.
"""
from __future__ import annotations

import argparse
import json

_STREAMS = {
    (0x01, 0x4A67),
    (0x08, 0x8501),
}
_RAWS = {0x001E, 0x001F}
_MASK16 = 0xFFFF
_MASK32 = 0xFFFFFFFF
_MASK24 = 0xFFFFFF


def run_selector07_predelay(raw_word: int, destination: int,
                            offset_word: int) -> dict[str, int]:
    """Run the captured FFF979CC operation for one allowed stream/raw tuple.

    MULS.W sign-extends the raw word and writes a signed 32-bit product to D2.
    ADD.W and ADDQ.W wrap the low D2 word independently while preserving its
    high word; ASL.L then wraps the complete 32-bit register. The host writer
    receives D2's low 24 bits.
    """
    if not isinstance(raw_word, int) or raw_word not in _RAWS:
        raise ValueError("only captured raw words 0x001E and 0x001F are supported")
    if not isinstance(destination, int) or not isinstance(offset_word, int) or (destination, offset_word) not in _STREAMS:
        raise ValueError("only captured stream pairs 01:4A67 and 08:8501 are supported")

    signed_raw = raw_word if raw_word < 0x8000 else raw_word - 0x10000
    product = (signed_raw * 30) & _MASK32  # MULS.W -> 32-bit D2
    after_add_word = (product & 0xFFFF0000) | (((product & _MASK16) + offset_word) & _MASK16)
    after_addq_word = (after_add_word & 0xFFFF0000) | (((after_add_word & _MASK16) + 1) & _MASK16)
    after_shift = (after_addq_word << 8) & _MASK32
    return {
        "destination": destination,
        "product_d2": product,
        "after_addw_d2": after_add_word,
        "after_addqw_d2": after_addq_word,
        "after_asl_l_d2": after_shift,
        "host_value24": after_shift & _MASK24,
    }


def captured_transition_sequence() -> list[dict[str, object]]:
    """Return the initial 30, Up to 31, Down to 30 captured write batches."""
    transitions = (("initial", 0x001E), ("up", 0x001F), ("down", 0x001E))
    streams = ((0x01, 0x4A67), (0x08, 0x8501))
    records = []
    for label, raw in transitions:
        writes = [run_selector07_predelay(raw, dest, offset) for dest, offset in streams]
        records.append({"transition": label, "raw_word": raw,
                        "ordered_writes": [{"gpr": f"{w['destination']:02X}",
                                            "value24": f"{w['host_value24']:06X}"}
                                           for w in writes]})
    return records


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=lambda s: int(s, 0), help="captured raw word 0x001E or 0x001F")
    parser.add_argument("stream", choices=("gpr01", "gpr08"))
    args = parser.parse_args()
    destination, offset = (0x01, 0x4A67) if args.stream == "gpr01" else (0x08, 0x8501)
    try:
        result = run_selector07_predelay(args.raw, destination, offset)
    except ValueError as exc:
        parser.error(str(exc))
    print(json.dumps({"selector": "07", "raw_word": f"0x{args.raw:04X}",
                      "destination": f"0x{destination:02X}",
                      "offset_word": f"0x{offset:04X}",
                      **{k: f"0x{v:08X}" for k, v in result.items() if k != "destination"},
                      "classification": "captured HALL Variation 1 samples only; not a full range model"}))


if __name__ == "__main__":
    main()
