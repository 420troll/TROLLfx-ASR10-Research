"""Portable exact reference for the validated HALL Variation-1 DECAY/LFD path.

This module models the instruction behavior of OS 3.53 handlers FFF9792C,
FFF97922, FFF97960 and FFF97998 for one verified operation-stream layout.
It is not a general ASR-10 parameter API and rejects other layouts/variations.
"""
from __future__ import annotations

from dataclasses import dataclass


SUPPORTED_LAYOUT = "ROM01_HALL_VARIATION_1_DECAY_LFD_STREAM_V1"
SUPPORTED_VARIATION = 1
OS_IMAGE_SHA256 = "fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf"
CODE_HASHES = {
    "selector05_wrapper_fff97922_fff9792c": "f98bd540889c028d0385147d3979e73c83d0a0b0cb451e74b593063e4f7e20c2",
    "joint_handler_fff9792c_fff97962": "f38632e68b5af396247f27b8ed5f82ed8860f802e734dc07ae8c6e015321befc",
    "coefficient_path_fff97960_fff97982": "2cad94a901705e5f17723091e57f85334459c4ba2b54cb048d3720f716572dec",
    "coefficient_helper_fff97998_fff979cc": "ef706de6146b97093922a2533160d177ad82eca2a144bf0f45c54dc18212bb23",
}


@dataclass(frozen=True)
class RegisterWrite:
    gpr: int
    value: int  # 24-bit host payload


def _signed8(value: int) -> int:
    return value - 0x100 if value & 0x80 else value


def _signed16(value: int) -> int:
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def _signed32(value: int) -> int:
    value &= 0xFFFFFFFF
    return value - 0x100000000 if value & 0x80000000 else value


def _coefficient_triple(decay_raw: int) -> tuple[int, int, int]:
    """Execute the modeled selector-03 clamp and FFF97998 helper operations."""
    # The captured operation stream provides floor 0x0C and ceiling 0x4C.
    coefficient_raw = min(0x4C, max(0x0C, decay_raw))
    x = coefficient_raw << 8

    # FFF9799C..979A2: D3w = -x; D5w = D3w; then signed MULS D2w,D5.
    neg_word = (-x) & 0xFFFF
    product = (_signed16(neg_word) * _signed16(x)) & 0xFFFFFFFF
    # FFF979A4..979AA: 32-bit wrapping ADD.L followed by arithmetic shift right 7.
    curve = (_signed32((product + 0x3FFFFFFF) & 0xFFFFFFFF) >> 7) & 0xFFFFFF
    gpr03 = (x << 8) & 0xFFFFFF
    gpr04 = (neg_word << 8) & 0xFFFFFF
    gpr05 = curve
    return gpr03, gpr04, gpr05


def reference_writes(decay_raw: int, lfd_raw: int, *, variation: int = 1,
                     operation_stream: str = SUPPORTED_LAYOUT,
                     coefficient_enabled: bool = True,
                     entry: str = "selector03") -> tuple[RegisterWrite, ...]:
    """Return original-order GPR writes for a verified HALL Variation-1 pair.

    ``decay_raw`` is the unsigned 7-bit DECAY state; ``lfd_raw`` is the raw
    unsigned byte interpreted as signed int8 by the OS. ``entry`` accepts only
    the two directly validated routes: selector 03 at FFF9792C and the
    selector 05 wrapper at FFF97922. Both are exhaustively equivalent for this
    operation stream. A false coefficient flag suppresses only GPR 03/04/05.
    """
    if variation != SUPPORTED_VARIATION:
        raise ValueError("only HALL Variation 1 has been directly validated")
    if operation_stream != SUPPORTED_LAYOUT:
        raise ValueError("unvalidated operation-stream layout; refusing to guess bounds/targets")
    if entry not in ("selector03", "selector05"):
        raise ValueError("entry must be selector03 or selector05")
    if not isinstance(decay_raw, int) or not 0 <= decay_raw <= 0x7F:
        raise ValueError("DECAY raw input must be an unsigned 7-bit value (0..127)")
    if not isinstance(lfd_raw, int) or not 0 <= lfd_raw <= 0xFF:
        raise ValueError("LFD raw input must be an unsigned byte (0..255)")
    if not isinstance(coefficient_enabled, bool):
        raise ValueError("coefficient_enabled must be bool; operation stream uses a nonzero gate")

    signed_lfd = _signed8(lfd_raw)
    summed = decay_raw + signed_lfd
    saturated_sum = min(0x7F, max(0, summed))
    lfd_delta = saturated_sum - decay_raw
    # MOVEQ #0 on sum<0 clears the saved DECAY byte; otherwise SWAP preserves it.
    packed_decay = 0 if summed < 0 else decay_raw
    gpr6e = (decay_raw << 16) & 0xFFFFFF
    gpr5b = ((lfd_delta & 0xFF) << 16) | (packed_decay & 0xFF)
    writes = [RegisterWrite(0x6E, gpr6e), RegisterWrite(0x5B, gpr5b)]
    if coefficient_enabled:
        writes.extend(RegisterWrite(gpr, value)
                      for gpr, value in zip((0x03, 0x04, 0x05), _coefficient_triple(decay_raw)))
    return tuple(writes)


def reference_by_entry(decay_raw: int, lfd_raw: int, **kwargs) -> dict[str, tuple[RegisterWrite, ...]]:
    """Return outputs for both verified entry routes, useful for comparison."""
    return {name: reference_writes(decay_raw, lfd_raw, entry=name, **kwargs)
            for name in ("selector03", "selector05")}
