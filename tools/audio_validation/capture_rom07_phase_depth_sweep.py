#!/usr/bin/env python3
"""Capture ROM07 Phase Depth edits in both directions using the original OS.

Firmware, disk, factory inventory and raw output log are caller-supplied local
files. The sweep starts with factory variation 1 and edits only Phase Depth.
"""
import argparse
import json
import os
import subprocess
from pathlib import Path


def button(args, at, code, hold=.08):
    args.extend(["--button", f"{at:.3f}:{code}:1", "--button", f"{at + hold:.3f}:{code}:0"])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cli", type=Path, required=True)
    ap.add_argument("--roms", type=Path, required=True)
    ap.add_argument("--disk", type=Path, required=True)
    ap.add_argument("--inventory", type=Path, required=True, help="private all-effects inventory.json")
    ap.add_argument("--output-log", type=Path, required=True, help="local raw CPU/DSP trace")
    ap.add_argument("--step-seconds", type=float, default=.30)
    args = ap.parse_args()
    inv = json.loads(args.inventory.read_text())
    raw = next(e["select_raw"] for e in inv["entries"] if e["id"] == 7)
    cmd = [str(args.cli), "--roms", str(args.roms), "--disk", str(args.disk), "--panel-log"]
    button(cmd, 15, 7)
    t = 16.0
    for value in range(8, raw + 1):
        cmd.extend(["--analog-at", f"{t:.3f}:5:{value}"])
        t += .15
    select_time = t
    button(cmd, t + 1.5, 5)
    button(cmd, t + 2.2, 9)
    t += 3.0
    # Starting from VAR=1, button 17 advances to Phase Depth, LCD ordinal 15.
    for i in range(15):
        button(cmd, t + .2 + i * .7, 17)
    edit_start = t + .2 + 15 * .7
    cursor = edit_start
    # Factory default is 99: descend to zero, then independently ascend to 99.
    for _ in range(99):
        button(cmd, cursor, 11); cursor += args.step_seconds
    for _ in range(99):
        button(cmd, cursor, 10); cursor += args.step_seconds
    end = cursor + 3.0
    cmd.extend(["--seconds", f"{end:.3f}"])
    env = os.environ.copy()
    env.update({"ASR_HOSTLOG": "1", "ESP_HOSTLOG": "1", "ASR_TABLE_READ_TRACE": "1",
                "ASR_ROUTE": "0,-1,-1,-1,0"})
    args.output_log.parent.mkdir(parents=True, exist_ok=True)
    with args.output_log.open("w") as stream:
        subprocess.run(cmd, stdout=stream, stderr=subprocess.STDOUT, env=env, check=True)
    print(json.dumps({"rom": 7, "variation": 1, "factory_depth": 99,
                      "phase_depth_edit_start_seconds": round(edit_start, 3),
                      "down_steps": 99, "up_steps": 99,
                      "phase_width_untouched": True,
                      "end_seconds": round(end, 3), "raw_local_log": str(args.output_log)}))


if __name__ == "__main__":
    main()
