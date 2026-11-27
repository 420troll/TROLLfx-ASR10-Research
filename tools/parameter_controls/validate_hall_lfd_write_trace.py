#!/usr/bin/env python3
"""Correlate completed LFD range steps with GPR 0x5B host writes.

This consumes a private emulator log locally and emits only a small derived
summary. It does not copy the OS image or trace payload into a repository.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from collections import defaultdict
from pathlib import Path


STEP_BEGIN = re.compile(
    r'segment=(\S+) direction=(\S+) step=(\d+) display="([^"]*)".*cycles=(\d+)'
)
STEP_DONE = re.compile(
    r'segment=(\S+) direction=(\S+) step=(\d+) before="([^"]*)" '
    r'after="([^"]*)" cycles=(\d+)'
)
GPR5B = re.compile(r'cycles=(\d+).*?gpr=5b regs=([^ ]+).*?a6mem=([^ ]+)')


def expected_payload(decay: int, lfd_byte: int) -> tuple[int, int, int]:
    signed_lfd = lfd_byte - 256 if lfd_byte >= 128 else lfd_byte
    summed = signed_lfd + decay
    clamped = min(127, max(0, summed))
    effective_lfd = clamped - decay
    # The firmware's lower-clamp branch uses MOVEQ #0,D2. That clears the
    # preserved DECAY word as well as the low word before subtract/swap.
    packed_decay = 0 if summed < 0 else decay
    payload = ((effective_lfd & 0xFF) << 16) | (packed_decay & 0xFF)
    return payload, signed_lfd, summed


def parse(path: Path) -> dict:
    begins: dict[tuple[str, str, int], dict] = {}
    steps: list[dict] = []
    writes: list[dict] = []

    for line in path.open(errors="replace"):
        if line.startswith("PANEL_RANGE_STEP_BEGIN"):
            match = STEP_BEGIN.search(line)
            if match:
                key = (match[1], match[2], int(match[3]))
                begins[key] = {
                    "segment": match[1],
                    "direction": match[2],
                    "step": int(match[3]),
                    "display_before": match[4].strip(),
                    "cycle_begin": int(match[5]),
                }
        elif line.startswith("PANEL_RANGE_STEP_DONE"):
            match = STEP_DONE.search(line)
            if match:
                key = (match[1], match[2], int(match[3]))
                begin = begins.pop(key, None)
                if begin is not None:
                    begin.update(
                        display_before=match[4].strip(),
                        display_after=match[5].strip(),
                        cycle_done=int(match[6]),
                    )
                    steps.append(begin)
        if line.startswith("ESPCALL"):
            match = GPR5B.search(line)
            if match:
                regs = match[2].split(":")
                memory = match[3].split(":")
                if len(regs) >= 3 and len(memory) >= 10:
                    writes.append(
                        {
                            "cycle": int(match[1]),
                            "payload": int(regs[2], 16),
                            # A6MEM begins at A6-8: byte 8 is DECAY, byte 9 LFD.
                            "decay": int(memory[8], 16),
                            "lfd": int(memory[9], 16),
                        }
                    )

    by_segment: dict[str, list[dict]] = defaultdict(list)
    mismatches: list[dict] = []
    missing: list[dict] = []
    for step in steps:
        candidates = [
            write
            for write in writes
            if step["cycle_begin"] <= write["cycle"] <= step["cycle_done"]
        ]
        if not candidates:
            missing.append({"segment": step["segment"], "step": step["step"]})
            continue
        write = candidates[-1]
        expected, signed_lfd, summed = expected_payload(write["decay"], write["lfd"])
        row = {
            **step,
            "raw_decay": write["decay"],
            "raw_lfd_byte": write["lfd"],
            "signed_lfd": signed_lfd,
            "signed_sum": summed,
            "observed_gpr5b": f"0x{write['payload']:06X}",
            "expected_gpr5b": f"0x{expected:06X}",
            "match": expected == write["payload"],
        }
        by_segment[step["segment"]].append(row)
        if not row["match"]:
            mismatches.append(row)

    return {
        "schema": "trollfx.asr10.hall_lfd_write_trace_check.v1",
        "input": str(path),
        "input_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "completed_steps": len(steps),
        "gpr5b_writes": len(writes),
        "matched_steps": len(steps) - len(missing),
        "missing_step_writes": missing,
        "formula_mismatch_count": len(mismatches),
        "formula_mismatches": mismatches,
        "unique_lfd_raw_state_bytes": sorted(
            {row["raw_lfd_byte"] for rows in by_segment.values() for row in rows}
        ),
        "segments": {
            name: {
                "steps": len(rows),
                "decay_raw_values": sorted({row["raw_decay"] for row in rows}),
                "lfd_raw_byte_min": min(row["raw_lfd_byte"] for row in rows),
                "lfd_raw_byte_max": max(row["raw_lfd_byte"] for row in rows),
                "distinct_lfd_raw_bytes": len({row["raw_lfd_byte"] for row in rows}),
                "first": rows[0],
                "middle": rows[len(rows) // 2],
                "last": rows[-1],
                "lower_clamp_examples": [
                    row for row in rows if row["signed_sum"] < 0
                ][:2],
                "upper_clamp_examples": [
                    row for row in rows if row["signed_sum"] > 127
                ][:2],
            }
            for name, rows in by_segment.items()
        },
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace_log", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    result = parse(args.trace_log)
    rendered = json.dumps(result, indent=2, sort_keys=True) + "\n"
    if args.output:
        args.output.write_text(rendered)
    else:
        sys.stdout.write(rendered)
    return 1 if result["formula_mismatch_count"] or result["missing_step_writes"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
