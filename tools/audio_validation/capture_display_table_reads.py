#!/usr/bin/env python3
"""Capture the ROM37 Width editor's CPU reads of the original display table.

The raw emulator log must be written outside this repository. The companion
OpenASR trace patch is required for ASR_TABLE_READ_TRACE and optional
instruction-level output.
"""
from __future__ import annotations

import argparse
import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def button(args: list[str], at: float, code: int, hold: float = 0.05) -> None:
    args.extend(["--button", f"{at:.3f}:{code}:1", "--button", f"{at + hold:.3f}:{code}:0"])


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--cli", type=Path, required=True)
    p.add_argument("--rom-dir", type=Path, required=True)
    p.add_argument("--os-image", type=Path, required=True)
    p.add_argument("--selector-inventory", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True, help="private raw log outside this repository")
    p.add_argument("--trace-from", default="f8aebc", help="optional Musashi trace PC; use empty string to disable")
    p.add_argument("--trace-count", type=int, default=60)
    a = p.parse_args()
    output = a.output.expanduser().resolve()
    if output == ROOT or ROOT in output.parents:
        p.error("raw trace output must be outside the repository")
    selector = next(x for x in __import__("json").loads(a.selector_inventory.read_text())["entries"] if x["id"] == 37)
    target = int(selector["select_raw"])
    args = [str(a.cli.resolve()), "--roms", str(a.rom_dir.resolve()), "--disk", str(a.os_image.resolve()), "--panel-log"]
    if a.trace_from:
        args.extend(["--trace-from", a.trace_from, str(a.trace_count)])
    button(args, 15.0, 7)
    t = 16.0
    for raw in range(8, target + 1):
        args.extend(["--analog-at", f"{t:.3f}:5:{raw}"])
        t += 0.15
    button(args, t + 1.50, 5)  # Edit
    button(args, t + 2.20, 9)  # Effects
    page = t + 3.20
    for i in range(4):
        button(args, page + 0.35 * i, 17)  # VAR -> BUS1 -> BUS2 -> Phase Rate -> Width
    button(args, page + 2.00, 10)  # one short increment
    button(args, page + 3.00, 11)  # decrement across a changed table value
    button(args, page + 4.00, 11)  # decrement across a repeated table value
    args[args.index("--panel-log"):args.index("--panel-log")] = ["--seconds", f"{page + 6.00:.3f}"]
    env = os.environ.copy()
    env.update(ASR_TABLE_READ_TRACE="1", ASR_ROUTE="-1,-1,1,-1,0", ASR_TEST_SINE="440:0.25")
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w", encoding="utf-8", errors="replace") as log:
        subprocess.run(args, stdout=log, stderr=subprocess.STDOUT, env=env, check=True)
    print(f"private log written: {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
