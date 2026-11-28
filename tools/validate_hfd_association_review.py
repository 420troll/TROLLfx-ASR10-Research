#!/usr/bin/env python3
"""Validate the bounded, hash-bound HFD selector association review."""
import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs/hall_interaction_recovery"
REPORT = DOCS / "HFD_02_0A_ASSOCIATION_REVIEW_V1.json"
PARENT = DOCS / "HFD_DISPATCH_TRACE_V1.json"


def fail(message):
    raise SystemExit(f"FAIL: {message}")


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def source(entry):
    path = Path(entry["path"])
    if not path.is_file():
        fail(f"private trace missing: {path}")
    actual = digest(path)
    if actual != entry["sha256"]:
        fail(f"trace hash mismatch: {path}: {actual}")
    return path.read_text(errors="replace").splitlines()


report = json.loads(REPORT.read_text())
parent = json.loads(PARENT.read_text())
edit_lines = source(report["trace_provenance"]["edit"])
control_lines = source(report["trace_provenance"]["matched_no_edit"])

# Dispatch records must show selector bytes, A3+8 operation and resolved target.
dispatch = [line for line in edit_lines if "ESPTRACE_TRIGGER type=dispatch" in line]
for selector, target, a3p8, a6 in [
    ("02", "fff978f4", "027c7d00", "02a6ea"),
    ("0a", "fff97a2c", "0a6d6c00", "02a6f0"),
    ("0a", "fff97a2c", "0a020000", "02a6f1"),
]:
    pattern = rf"(?=.*selector={selector})(?=.*a3p8={a3p8})(?=.*table_target={target})(?=.*a6={a6})"
    if not any(re.search(pattern, line) for line in dispatch):
        fail(f"missing observed dispatch: {pattern}")


def event(lines, cycle, gpr, value):
    pattern = rf"ESPHOST event=\d+ cycles={cycle} .* gpr {gpr} <- {value} t=([0-9.]+)"
    for index, line in enumerate(lines):
        m = re.search(pattern, line)
        if m:
            return index, float(m.group(1))
    fail(f"missing ordered host commit: cycle={cycle} GPR={gpr} value={value}")


ordered = [
    event(edit_lines, 482258936, "7c", "3d0000"),
    event(edit_lines, 482260334, "7d", "7fff00"),
    event(edit_lines, 482296452, "6d", "280000"),
    event(edit_lines, 482297834, "6c", "57ffff"),
    event(edit_lines, 482299594, "02", "6e0000"),
    event(edit_lines, 482302276, "00", "11ffff"),
    event(edit_lines, 482304062, "6a", "000873"),
    event(edit_lines, 482305862, "68", "000600"),
    event(edit_lines, 482307694, "01", "4dec00"),
    event(edit_lines, 482309240, "08", "888600"),
    event(edit_lines, 482320156, "6d", "290000"),
    event(edit_lines, 482321538, "6c", "56ffff"),
]
if [i for i, _ in ordered] != sorted(i for i, _ in ordered):
    fail("host commit sequence order differs from report")

# In the matched stable no-edit interval, the four disputed/target GPRs are quiet.
window = report["trace_provenance"]["no_edit_steady_control_window_s"]
target = re.compile(r"gpr (?:6c|6d|7c|7d) <-")
steady = []
for line in control_lines:
    tm = re.search(r"\bt=([0-9.]+)", line)
    if "ESPHOST" in line and tm and window[0] <= float(tm.group(1)) <= window[1] and target.search(line):
        steady.append(line)
if steady:
    fail(f"target writes found in no-edit steady interval: {steady[:3]}")
if sum("ESPTRACE_TRIGGER type=dispatch" in line for line in control_lines):
    # The matched no-edit run is expected to contain no instrumented dispatcher snapshots.
    fail("unexpected dispatch snapshot in matched no-edit control")

# A pre-editor HALL load/setup interval independently contains paired 7C/7D writes.
setup = report["trace_provenance"]["no_edit_setup_sequence_s"]
setup_writes = {"7c": [], "7d": []}
for line in control_lines:
    tm = re.search(r"\bt=([0-9.]+)", line)
    m = re.search(r"ESPHOST event=\d+ cycles=\d+ .* gpr (7c|7d) <- ([0-9a-f]+) t=([0-9.]+)", line)
    if m and setup[0] <= float(m.group(3)) <= setup[1]:
        setup_writes[m.group(1)].append((m.group(2), float(m.group(3))))
for gpr in ("7c", "7d"):
    if len(setup_writes[gpr]) < 37:
        fail(f"expected pre-editor setup writes for GPR {gpr}, found {len(setup_writes[gpr])}")
if setup_writes["7c"][0][0] != "3d0000" or setup_writes["7c"][1][0] != "000000":
    fail("unexpected 0x7C setup sequence prefix")
if any(value != "7fff00" for value, _ in setup_writes["7d"][:37]):
    fail("unexpected 0x7D setup sequence values")

# Display/raw reference remains independently sourced from the accepted observation table.
table = json.loads((DOCS / "HALL_HFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json").read_text())
for display, raw in ((31, 40), (32, 41)):
    row = next((r for r in table["display_to_raw"] if r["display"] == display), None)
    if row is None or raw not in row["up_arrival_raw_codes"] or raw not in row["down_arrival_raw_codes"]:
        fail(f"HFD display/raw directional observation missing: {display}/{raw}")

print("PASS: trace hashes, selector/handler snapshots, ordered host commits, matched no-edit window, pre-editor 7C/7D setup writes, and HFD raw/display cross-reference")
print("LIMIT: one adjacent transition only; 7C/7D purpose and strict callback exclusivity remain unresolved")
