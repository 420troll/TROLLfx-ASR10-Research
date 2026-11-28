"""Instruction-exact reference for the captured HALL Variation-1 selector-07 stream.

Unlike the earlier anchor-only helper, this analysis variant accepts the
descriptor-supported manual domain 0..500. It does not assert behavior for
other effects, variations, operation records, or wider 16-bit inputs.
"""
from __future__ import annotations

_STREAMS = {(0x01, 0x4A67), (0x08, 0x8501)}
_MASK16 = 0xFFFF
_MASK32 = 0xFFFFFFFF
_MASK24 = 0xFFFFFF


def run_selector07_predelay(raw_word: int, destination: int, offset_word: int) -> dict[str, int]:
    """Model the 68000 handler's exact word/long operations for this HALL stream."""
    if not isinstance(raw_word, int) or not 0 <= raw_word <= 500:
        raise ValueError("only the HALL Variation-1 descriptor/manual range 0..500 is supported")
    if not isinstance(destination, int) or not isinstance(offset_word, int) or (destination, offset_word) not in _STREAMS:
        raise ValueError("only captured stream pairs 01:4A67 and 08:8501 are supported")

    signed_raw = raw_word if raw_word < 0x8000 else raw_word - 0x10000
    product = (signed_raw * 30) & _MASK32  # MULS.W #$1E,D2; 32-bit D2 result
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
