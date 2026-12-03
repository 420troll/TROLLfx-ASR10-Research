#!/usr/bin/env python3
"""Capture one isolated stereo impulse route in the original OS runner.

All firmware, disk images, executables and WAV/log outputs are caller-supplied
local paths. This tool emits research captures only; it changes no DSP program.
"""
import argparse
import json
import os
import subprocess
from pathlib import Path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cli", type=Path, required=True)
    ap.add_argument("--roms", type=Path, required=True)
    ap.add_argument("--disk", type=Path, required=True)
    ap.add_argument("--inventory", type=Path, required=True)
    ap.add_argument("--capture-root", type=Path, required=True)
    ap.add_argument("--rom", type=int, required=True, choices=range(1, 51))
    ap.add_argument("--port", type=int, required=True, choices=(0, 2, 3))
    ap.add_argument("--seconds-per-selection-step", type=float, default=.15)
    args = ap.parse_args()
    inv = json.loads(args.inventory.read_text())
    raw = next(e["select_raw"] for e in inv["entries"] if e["id"] == args.rom)
    t = 16.0
    for _ in range(8, raw + 1):
        t += args.seconds_per_selection_step
    select = t
    t += 3.0
    impulse_at, end = t + 1.0, t + 7.0
    route = ["-1"] * 4
    route[args.port] = "0"
    route = ",".join(route) + ",0"
    name = f"port{args.port}-impulse-host"
    out_dir = args.capture_root / f"rom{args.rom:02d}"
    out_dir.mkdir(parents=True, exist_ok=True)
    wav = out_dir / f"{name}.wav"
    log = out_dir / f"{name}.log"
    cmd = [str(args.cli), "--roms", str(args.roms), "--disk", str(args.disk),
           "--panel-log", "--wav", str(wav), "--seconds", f"{end:.3f}"]
    def button(at, code):
        cmd.extend(["--button", f"{at:.3f}:{code}:1", "--button", f"{at + .18:.3f}:{code}:0"])
    button(15, 7)
    at = 16.0
    for state in range(8, raw + 1):
        cmd.extend(["--analog-at", f"{at:.3f}:5:{state}"])
        at += args.seconds_per_selection_step
    button(select + 1.5, 5)
    button(select + 2.2, 9)
    env = os.environ.copy()
    env.update({"ASR_ROUTE": route, "ASR_TEST_IMPULSE_AT": f"{impulse_at:.3f}",
                "ASR_TEST_IMPULSE_AMP": "0.25", "ASR_TEST_IMPULSE_SIDE": "both",
                "ASR_ZERO_UNROUTED_SERIAL": "1", "ESP_HOSTLOG": "1"})
    with log.open("w") as stream:
        subprocess.run(cmd, stdout=stream, stderr=subprocess.STDOUT, env=env, check=True)
    print(json.dumps({"rom": args.rom, "variation": 1, "input_port": args.port,
                      "route": route, "selected_raw": raw, "impulse_at_seconds": impulse_at,
                      "wav": str(wav), "log": str(log)}))


if __name__ == "__main__":
    main()
