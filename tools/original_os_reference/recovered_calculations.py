"""Instruction-width arithmetic model for the original FFF97998 routine.

The implementation below follows the captured 68000 operations over all
16-bit D2 low-word values. Exhaustive arithmetic coverage is not evidence that
all such inputs are legal or reachable from any particular caller. Normal OS
HALL evidence covers D2=0x3400; bounded direct-call evidence also covers
D2=0x4000.
"""
from __future__ import annotations


def fff97998(x_word: int, *, d3_upper_word: int = 0) -> tuple[int, int, int]:
    """Return ordered low-24-bit outputs for FFF97998.

    This applies the exact sequence: MOVE.W D2,D3; NEG.W D3; MOVE.W D3,D5;
    MULS.W D2,D5; ADD.L #$3FFFFFFF,D5; ASR.L #7,D5; then ASL.L #8 on D3
    and D2. In particular, NEG.W wraps at 16 bits before MULS.W. Thus the
    0x8000 case differs from a mathematical `-signed_x*x` simplification.
    The only caller inputs with linked HALL OS evidence are 0x3400 and direct
    probe 0x4000; other values are arithmetic-model results, not legal-state
    claims.
    """
    return tuple(fff97998_instruction_trace(x_word, d3_upper_word=d3_upper_word)["outputs24"])


def fff97998_instruction_trace(x_word: int, *, d2_upper_word: int = 0,
                               d3_upper_word: int = 0) -> dict[str, object]:
    """Expose 32/16-bit intermediate values for auditable instruction tests."""
    mask16, mask32 = 0xFFFF, 0xFFFFFFFF
    x = x_word & mask16
    d2_entry = ((d2_upper_word & mask16) << 16) | x
    d3_entry = ((d3_upper_word & mask16) << 16) | x  # MOVE.W D2,D3 preserves upper word
    d3_neg_word = (-x) & mask16              # NEG.W D3, modulo 2^16
    d3_after_neg = (d3_entry & 0xFFFF0000) | d3_neg_word
    signed_d3_low = d3_neg_word - 0x10000 if d3_neg_word & 0x8000 else d3_neg_word
    signed_d2_low = x - 0x10000 if x & 0x8000 else x
    d5_after_muls = (signed_d3_low * signed_d2_low) & mask32  # MULS.W replaces D5 long
    d5_after_add = (d5_after_muls + 0x3FFFFFFF) & mask32      # ADD.L wraps
    signed_d5_after_add = d5_after_add - 0x100000000 if d5_after_add & 0x80000000 else d5_after_add
    d5_after_asr = (signed_d5_after_add >> 7) & mask32        # ASR.L arithmetic
    d3_after_asl = (d3_after_neg << 8) & mask32
    d2_after_asl = (d2_entry << 8) & mask32
    outputs24 = (d2_after_asl & 0xFFFFFF,
                 d3_after_asl & 0xFFFFFF,
                 d5_after_asr & 0xFFFFFF)
    return {
        "d2_entry": d2_entry,
        "d3_entry_after_move_w": d3_entry,
        "d3_neg_low_word": d3_neg_word,
        "d3_after_neg_w": d3_after_neg,
        "muls_signed_left": signed_d3_low,
        "muls_signed_right": signed_d2_low,
        "d5_after_muls_w": d5_after_muls,
        "d5_after_add_l": d5_after_add,
        "d5_after_asr_l": d5_after_asr,
        "d3_after_asl_l": d3_after_asl,
        "d2_after_asl_l": d2_after_asl,
        "outputs24": outputs24,
    }


def fff97998_ordered_writes(x_word: int, destinations: tuple[int, int, int] = (0, 0, 0)) -> list[dict[str, int]]:
    """Package the helper outputs in observed destination order.

    Destinations are supplied by the caller's operation stream. No register
    meaning is inferred by this helper.
    """
    if len(destinations) != 3:
        raise ValueError("FFF97998 requires exactly three operation-stream destinations")
    values = fff97998(x_word)
    return [{"register": reg & 0xff, "value_24": value}
            for reg, value in zip(destinations, values)]
