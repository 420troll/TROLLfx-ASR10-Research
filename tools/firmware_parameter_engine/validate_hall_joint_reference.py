#!/usr/bin/env python3
"""Differentially check the portable HALL oracle against original 68000 calls."""
from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import subprocess
import sys
import tempfile
import time
from pathlib import Path


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def _load(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


probe = _load("hall_joint_direct_probe", HERE / "hall_joint_direct_probe.py")
oracle = _load("hall_joint_reference", HERE / "hall_joint_reference.py")


def _canonical(d: int, r: int, writes) -> bytes:
    return bytes((d, r)) + b"".join(w.value.to_bytes(3, "big") for w in writes)


def validate(rom_path: Path, supplied_sha: str) -> dict:
    started = time.monotonic()
    image = rom_path.read_bytes()
    supplied = supplied_sha.lower().removeprefix("sha256:")
    if supplied != oracle.OS_IMAGE_SHA256 or hashlib.sha256(image).hexdigest() != oracle.OS_IMAGE_SHA256:
        raise ValueError(f"ROM must match {oracle.OS_IMAGE_SHA256}")
    if len(image) != 0x40000:
        raise ValueError("expected 256 KiB interleaved OS 3.53 image")
    for name, (start, end, expected) in probe.CODE_RANGES.items():
        actual = hashlib.sha256(image[start - 0xFFF80000:end - 0xFFF80000]).hexdigest()
        if actual != expected:
            raise ValueError(f"code identity mismatch: {name}")

    direct_hash = hashlib.sha256()
    wrapper_hash = hashlib.sha256()
    oracle_hash = hashlib.sha256()
    pairs = 0
    checked_groups = 0
    checked_packed = 0
    with tempfile.TemporaryDirectory(prefix="asr10-hall-reference-diff-") as td:
        executable = Path(td) / "hall-joint-probe"
        probe._compile(executable)
        process = subprocess.Popen([str(executable), str(rom_path), "--full-grid"],
                                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        assert process.stdout is not None
        try:
            for index, line in enumerate(process.stdout):
                fields = line.strip().split(",")
                if len(fields) != 12:
                    raise ValueError(f"invalid direct probe row {index}")
                d, r = int(fields[0], 16), int(fields[1], 16)
                if (d, r) != divmod(index, 256):
                    raise ValueError(f"unexpected pair order at row {index}")
                direct = tuple(int(v, 16) for v in fields[2:7])
                wrapper = tuple(int(v, 16) for v in fields[7:12])
                refs = oracle.reference_by_entry(d, r)
                expected03 = tuple(w.value for w in refs["selector03"])
                expected05 = tuple(w.value for w in refs["selector05"])
                if direct != expected03 or wrapper != expected05 or expected03 != expected05:
                    raise ValueError(f"oracle mismatch at DECAY={d:02X}, LFD={r:02X}")
                direct_record = bytes((d, r)) + b"".join(v.to_bytes(3, "big") for v in direct)
                wrapper_record = bytes((d, r)) + b"".join(v.to_bytes(3, "big") for v in wrapper)
                direct_hash.update(direct_record)
                wrapper_hash.update(wrapper_record)
                oracle_hash.update(_canonical(d, r, refs["selector03"]))
                group = probe.CAPTURED_GROUPS.get((d, r))
                if group is not None:
                    modeled = {w.gpr: w.value for w in refs["selector03"]}
                    if modeled != group:
                        raise ValueError(f"independent five-write fixture mismatch at {d:02X}/{r:02X}")
                    checked_groups += 1
                packed = probe.CAPTURED_PACKED_5B.get((d, r))
                if packed is not None:
                    modeled = {w.gpr: w.value for w in refs["selector03"]}
                    if modeled[0x5B] != packed:
                        raise ValueError(f"independent GPR5B fixture mismatch at {d:02X}/{r:02X}")
                    checked_packed += 1
                pairs += 1
            stderr = process.stderr.read() if process.stderr else ""
            code = process.wait()
            if code != 0:
                raise ValueError(f"Musashi probe failed ({code}): {stderr[-1000:]}")
        except Exception:
            process.kill()
            process.wait()
            raise

        if pairs != 32768:
            raise ValueError(f"incomplete direct-call matrix: {pairs}/32768")
        if direct_hash.hexdigest() != wrapper_hash.hexdigest() or direct_hash.hexdigest() != oracle_hash.hexdigest():
            raise ValueError("canonical result digests differ")

        gate_count = 0
        for d in (0x00, 0x34, 0x7F):
            for r in (0x80, 0x08, 0x7F):
                run = subprocess.run([str(executable), str(rom_path), hex(d), hex(r), "0x00"],
                                     check=True, text=True, capture_output=True)
                actual03, actual05 = probe._parse_run(run.stdout)
                expected03 = {w.gpr: w.value for w in oracle.reference_writes(d, r, coefficient_enabled=False, entry="selector03")}
                expected05 = {w.gpr: w.value for w in oracle.reference_writes(d, r, coefficient_enabled=False, entry="selector05")}
                if actual03 != expected03 or actual05 != expected05:
                    raise ValueError(f"zero-enable mismatch at DECAY={d:02X}, LFD={r:02X}")
                if 0x03 in actual03 or 0x04 in actual03 or 0x05 in actual03:
                    raise ValueError("zero-enable path emitted coefficient GPRs")
                gate_count += 1

    oracle_sha = hashlib.sha256((HERE / "hall_joint_reference.py").read_bytes()).hexdigest()
    probe_sha = hashlib.sha256((HERE / "hall_joint_direct_probe.cpp").read_bytes()).hexdigest()
    return {
        "schema": "asr10.hall_joint_portable_reference_differential.v1",
        "firmware_sha256": oracle.OS_IMAGE_SHA256,
        "code_range_sha256": {name: values[2] for name, values in probe.CODE_RANGES.items()},
        "operation_stream": oracle.SUPPORTED_LAYOUT,
        "variation": oracle.SUPPORTED_VARIATION,
        "direct_pairs": pairs,
        "entry_calls": {"selector03_fff9792c": pairs, "selector05_wrapper_fff97922": pairs},
        "zero_enable_cases": gate_count,
        "capture_fixtures_checked": {"complete_groups": checked_groups, "packed_5b_examples": checked_packed},
        "differential": {"mismatches": 0, "entry_routes_equal": True,
                         "direct_sha256": direct_hash.hexdigest(), "wrapper_sha256": wrapper_hash.hexdigest(),
                         "portable_oracle_sha256": oracle_hash.hexdigest(), "all_three_equal": True},
        "source_sha256": {"portable_oracle": oracle_sha, "musashi_probe_cpp": probe_sha,
                           "differential_validator": hashlib.sha256(Path(__file__).read_bytes()).hexdigest()},
        "runtime_seconds": round(time.monotonic() - started, 3),
        "payload_policy": "No ROM bytes, full traces, register payload lists, or per-pair result rows are written to the report.",
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--boot-rom", type=Path, required=True)
    ap.add_argument("--sha256", required=True)
    ap.add_argument("--output", type=Path, required=True, help="summary JSON path only; no pair rows")
    a = ap.parse_args()
    try:
        result = validate(a.boot_rom, a.sha256)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        ap.error(str(exc))
    a.output.write_text(json.dumps(result, indent=2) + "\n")
    print(f"PASS {result['direct_pairs']} pairs; mismatches=0; runtime={result['runtime_seconds']}s")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
