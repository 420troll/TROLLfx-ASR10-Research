#!/usr/bin/env python3
"""Directly call OS 3.53 HALL DECAY/LFD handlers in Musashi from a private ROM."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
ROM_SHA256 = "fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf"
CODE_RANGES = {
    "selector05_wrapper": (0xFFF97922, 0xFFF9792C, "f98bd540889c028d0385147d3979e73c83d0a0b0cb451e74b593063e4f7e20c2"),
    "selector03_joint_handler": (0xFFF9792C, 0xFFF97962, "f38632e68b5af396247f27b8ed5f82ed8860f802e734dc07ae8c6e015321befc"),
    "selector03_coefficient_path": (0xFFF97960, 0xFFF97982, "2cad94a901705e5f17723091e57f85334459c4ba2b54cb048d3720f716572dec"),
    "shared_coefficient_helper": (0xFFF97998, 0xFFF979CC, "ef706de6146b97093922a2533160d177ad82eca2a144bf0f45c54dc18212bb23"),
}
CAPTURED_GROUPS = {
    (0x34, 0x08): {0x6E: 0x340000, 0x5B: 0x080034, 0x03: 0x340000, 0x04: 0xCC0000, 0x05: 0x6ADFFF},
    (0x34, 0x07): {0x6E: 0x340000, 0x5B: 0x070034, 0x03: 0x340000, 0x04: 0xCC0000, 0x05: 0x6ADFFF},
    (0x35, 0x08): {0x6E: 0x350000, 0x5B: 0x080035, 0x03: 0x350000, 0x04: 0xCB0000, 0x05: 0x6A0DFF},
    (0x35, 0x07): {0x6E: 0x350000, 0x5B: 0x070035, 0x03: 0x350000, 0x04: 0xCB0000, 0x05: 0x6A0DFF},
    (0x35, 0x06): {0x6E: 0x350000, 0x5B: 0x060035, 0x03: 0x350000, 0x04: 0xCB0000, 0x05: 0x6A0DFF},
}
CAPTURED_PACKED_5B = {
    (0x34, 0xCB): 0xCC0000,  # signed sum -1: lower branch clears the preserved DECAY byte
    (0x34, 0xCC): 0xCC0034,  # signed sum 0
    (0x34, 0x4C): 0x4B0034,  # signed sum 128: upper clamp
    (0x34, 0x7F): 0x4B0034,  # upper saturation
    (0x7F, 0x08): 0x00007F,  # high DECAY; packed LFD coefficient clamps to zero
}
PAIR_RE = re.compile(r"([0-9a-fA-F]{1,2})=([0-9a-fA-F]{1,6})")


def signed8(value: int) -> int:
    return value - 256 if value & 0x80 else value


def coefficient_group(decay_raw: int, lower: int = 0x0C, upper: int = 0x4C) -> dict[int, int]:
    """Bit-accurate model of the selector-03 clamp followed by 0xFFF97998."""
    d = min(upper, max(lower, decay_raw))
    x = d << 8
    neg_word = (-x) & 0xFFFF
    neg_signed = neg_word - 0x10000 if neg_word & 0x8000 else neg_word
    product = (neg_signed * x) & 0xFFFFFFFF
    adjusted = (product + 0x3FFFFFFF) & 0xFFFFFFFF
    signed_adjusted = adjusted - 0x100000000 if adjusted & 0x80000000 else adjusted
    curve = (signed_adjusted >> 7) & 0xFFFFFF
    return {0x03: (x << 8) & 0xFFFFFF, 0x04: (neg_word << 8) & 0xFFFFFF, 0x05: curve}


def packed_lfd_group(decay_raw: int, lfd_raw: int) -> dict[int, int]:
    """Bit-accurate model of selector-03's raw pair packing in GPR 6E/5B."""
    signed_lfd = signed8(lfd_raw)
    summed = signed_lfd + decay_raw
    saturated = min(127, max(0, summed))
    delta = saturated - decay_raw
    low_byte = 0 if summed < 0 else decay_raw
    return {0x6E: (decay_raw << 16) & 0xFFFFFF,
            0x5B: ((delta & 0xFF) << 16) | (low_byte & 0xFF)}


def _compile(executable: Path) -> None:
    musashi = ROOT / "musashi"
    with tempfile.TemporaryDirectory(prefix="asr10-hall-direct-obj-") as td:
        objdir = Path(td)
        objects = []
        sources = [musashi / "m68kcpu.c", musashi / "m68kops.c", musashi / "m68kdasm.c",
                   musashi / "softfloat" / "softfloat.c"]
        for src in sources:
            obj = objdir / (src.stem + ".o")
            cmd = ["cc", "-O2", f"-I{musashi}", f"-I{musashi / 'softfloat'}", "-c", str(src), "-o", str(obj)]
            subprocess.run(cmd, check=True, cwd=ROOT)
            objects.append(obj)
        cmd = ["c++", "-O2", "-std=c++17", f"-I{musashi}",
               str(ROOT / "tools/firmware_parameter_engine/hall_joint_direct_probe.cpp"),
               *map(str, objects), "-o", str(executable)]
        subprocess.run(cmd, check=True, cwd=ROOT)


def _parse_run(text: str) -> tuple[dict[int, int], dict[int, int]]:
    rows = {}
    for line in text.splitlines():
        label, _, tail = line.partition(" ")
        if label not in ("selector03", "selector05"):
            continue
        rows[label] = {int(m[1], 16): int(m[2], 16) for m in PAIR_RE.finditer(tail)}
    if set(rows) != {"selector03", "selector05"}:
        raise ValueError(f"unexpected direct-call output: {text!r}")
    return rows["selector03"], rows["selector05"]


def run(rom_path: Path, supplied_sha: str, decays: list[int], lfds: list[int], check_gate: bool) -> dict:
    raw = rom_path.read_bytes()
    expected_sha = supplied_sha.lower().removeprefix("sha256:")
    if expected_sha != ROM_SHA256 or hashlib.sha256(raw).hexdigest() != ROM_SHA256:
        raise ValueError(f"boot ROM must match pinned SHA-256 {ROM_SHA256}")
    if len(raw) != 0x40000:
        raise ValueError("expected the 256 KiB interleaved boot-ROM image")
    for name, (start, end, expected) in CODE_RANGES.items():
        code = raw[start - 0xFFF80000:end - 0xFFF80000]
        if hashlib.sha256(code).hexdigest() != expected:
            raise ValueError(f"correct OS code-range hash mismatch: {name}")
    if any(not 0 <= d <= 255 for d in decays) or any(not 0 <= r <= 255 for r in lfds):
        raise ValueError("raw inputs must be unsigned bytes")

    with tempfile.TemporaryDirectory(prefix="asr10-hall-direct-") as td:
        exe = Path(td) / "hall-joint-probe"
        _compile(exe)
        cases = []
        for decay in decays:
            for lfd in lfds:
                process = subprocess.run([str(exe), str(rom_path), hex(decay), hex(lfd), "0x7f"],
                                         check=True, text=True, capture_output=True)
                direct03, via05 = _parse_run(process.stdout)
                expected = {**packed_lfd_group(decay, lfd), **coefficient_group(decay)}
                if direct03 != expected or via05 != expected:
                    raise ValueError(f"original-code output mismatch at DECAY={decay:02x}, LFD={lfd:02x}: {process.stdout}")
                if direct03 != via05:
                    raise ValueError("selector-03 direct and selector-05 wrapper paths diverged")
                evidence = {"kind": "captured_five_write_group", "capture_commitment": "HALL_JOINT_PARAMETER_EVIDENCE_V1"} if (decay, lfd) in CAPTURED_GROUPS else None
                if evidence and expected != CAPTURED_GROUPS[(decay, lfd)]:
                    raise ValueError(f"captured five-write group mismatch at {decay:02x}/{lfd:02x}")
                packed_observed = CAPTURED_PACKED_5B.get((decay, lfd))
                if packed_observed is not None and expected[0x5B] != packed_observed:
                    raise ValueError(f"captured GPR5B mismatch at {decay:02x}/{lfd:02x}")
                cases.append({"decay_raw": f"0x{decay:02X}", "lfd_raw_signed": signed8(lfd),
                              "lfd_raw_byte": f"0x{lfd:02X}",
                              "direct_selector03": {f"0x{k:02X}": f"0x{v:06X}" for k,v in sorted(direct03.items())},
                              "selector05_wrapper": {f"0x{k:02X}": f"0x{v:06X}" for k,v in sorted(via05.items())},
                              "matches_independent_os_capture": bool(evidence or packed_observed is not None)})
        gate = None
        if check_gate:
            process = subprocess.run([str(exe), str(rom_path), "0x34", "0x08", "0x00"],
                                     check=True, text=True, capture_output=True)
            direct03, via05 = _parse_run(process.stdout)
            expected = packed_lfd_group(0x34, 0x08)
            if direct03 != expected or via05 != expected:
                raise ValueError("coefficient flag zero did not suppress only the 03/04/05 group")
            gate = {"coefficient_flag": "0x00", "writes": {f"0x{k:02X}": f"0x{v:06X}" for k,v in sorted(via05.items())},
                    "suppressed_gprs": ["0x03", "0x04", "0x05"]}
    return {"schema": "asr10.hall_selector03_05_direct_call_grid.v1",
            "firmware_sha256": ROM_SHA256,
            "code_range_sha256": {k: v[2] for k,v in CODE_RANGES.items()},
            "operation_stream_scope": {"enabled": "nonzero coefficient flag", "decay_floor": "0x0C", "decay_ceiling": "0x4C", "coefficient_destinations": ["0x03", "0x04", "0x05"]},
            "grid": {"decay_raw_bytes": [f"0x{x:02X}" for x in decays], "lfd_raw_bytes": [f"0x{x:02X}" for x in lfds]},
            "direct_original_68000_calls_per_pair": ["selector 0x03 handler 0xFFF9792C", "selector 0x05 wrapper 0xFFF97922"],
            "grid_cases": cases, "zero_flag_gate": gate,
            "existing_os_validation": {
                "decay_sweep_log_sha256": "eedb43a1278cd7f179a8b596c583882a8935e19c1c7e9be1247e9a0df9f2a8cd",
                "decay_sweep_checked_groups": 210,
                "decay_sweep_distinct_decay_raw_bytes": 128,
                "decay_sweep_raw_min_max": [0, 127],
                "decay_sweep_coefficient_triple_mismatches": 0,
                "decay_sweep_note": "Read-only correlated GPR6E/5B/03/04/05 groups from the already captured range log; not a new sweep.",
                "lfd_sweep_log_sha256": "878f885b556200f93126a131d5385bf841ac698a9bf5b5fbe68c232c57d42b57",
                "lfd_sweep_completed_steps_at_decay_0x34": 385,
                "lfd_sweep_5b_formula_mismatches": 0,
                "joint_grid_evidence_sha256": "f2ac429a1ebc64a16b0abbdd01f75ae91a2113b0182b64e718ab2ff07e38f338",
                "joint_grid_full_groups_checked": ["0x34/0x08", "0x34/0x07", "0x35/0x08", "0x35/0x07", "0x35/0x06"],
                "joint_grid_scope": "HALL Variation 1 only; three matched-checkpoint captures and a small parameter interaction grid."
            },
            "interpretation": "Direct calls show the 03/04/05 coefficient triple is the shared 0xFFF97998 calculation applied to the stream-clamped DECAY raw (0x0C..0x4C). Selector 0x03 and selector 0x05 wrapper paths agree for sampled pairs; the 6E/5B pair is computed separately from raw DECAY plus signed LFD. This is bounded to the tested HALL Variation-1 operation stream.",
            "limits": ["The grid is a direct 68000 execution of the verified OS handlers with the captured Variation-1 operation-stream bounds; it is not a new panel sweep.", "Only listed values are directly sampled; no cross-variation or all-50 effect generalization."]}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--boot-rom", type=Path, required=True)
    ap.add_argument("--sha256", required=True)
    ap.add_argument("--decays", nargs="+", type=lambda x: int(x, 0), default=[0, 0x34, 0x35, 0x7F])
    ap.add_argument("--lfds", nargs="+", type=lambda x: int(x, 0), default=[0x80, 0xCB, 0xCC, 0x00, 0x06, 0x07, 0x08, 0x4C, 0x7F])
    ap.add_argument("--check-zero-flag", action="store_true")
    ap.add_argument("--output", type=Path)
    a = ap.parse_args()
    try:
        result = run(a.boot_rom, a.sha256, a.decays, a.lfds, a.check_zero_flag)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        ap.error(str(e))
    encoded = json.dumps(result, indent=2) + "\n"
    if a.output:
        a.output.write_text(encoded)
    else:
        print(encoded, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
