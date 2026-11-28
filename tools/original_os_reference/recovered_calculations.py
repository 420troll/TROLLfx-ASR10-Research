"""Executable arithmetic model for the observed FFF97998 68000 routine.

A bounded boot-ROM trace confirms the instruction sequence and all three
outputs for the HALL selector-03 call with D2=0x3400 and D3 upper word zero.
This validates that one captured input only; it is not yet a domain-wide
original-OS oracle, nor evidence that other callers use identical semantics.
"""
from __future__ import annotations


def fff97998(x_word: int, *, d3_upper_word: int = 0) -> tuple[int, int, int]:
    """Return modeled 24-bit outputs for the observed FFF97998 arithmetic.

    `x_word` is D2's low word at helper entry. The runtime trace confirms the
    instruction sequence for HALL selector 03 at x=0x3400, with D2 upper word
    and D3 upper word zero. The helper preserves D3's upper word, but shifting
    it left eight places moves it above the 24-bit host payload for that
    observed context. Other inputs and callers remain unverified.
    """
    x = x_word & 0xffff
    signed_x = x - 0x10000 if x & 0x8000 else x
    d3 = ((d3_upper_word & 0xffff) << 16) | x
    neg_word = (-((d3 & 0xffff))) & 0xffff
    d3_after_neg = (d3 & 0xffff0000) | neg_word
    d5 = ((-signed_x * signed_x) & 0xffffffff)
    d5 = (d5 + 0x3fffffff) & 0xffffffff
    signed_d5 = d5 - 0x100000000 if d5 & 0x80000000 else d5
    d5 = (signed_d5 >> 7) & 0xffffffff
    d3 = (d3_after_neg << 8) & 0xffffffff
    d2 = (x << 8) & 0xffffffff
    return d2 & 0xffffff, d3 & 0xffffff, d5 & 0xffffff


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
