#!/usr/bin/env python3
"""Render the TROLLfx Retro ASR palette with the official MIT SDK renderer.
Does not modify the SDK checkout. Outputs original generated graphics only.
"""
import argparse
import importlib.util
import json
import struct
from pathlib import Path

PALETTE = {
    "bg": "ff1b1d19", "body": "ff35392f", "bodyLight": "ff626b56",
    "bodyDark": "ff20241c", "track": "ff454c3e", "outline": "ff10140e",
    "pointer": "ffb7df89", "thumb": "ff9ba58e", "thumbLight": "ffc4d0b6",
    "thumbDark": "ff626e57", "ledOff": "ff31392a", "textOn": "ffe4edda",
}
ACCENT = "ffb7df89"
THEME = "retro-asr"

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--sdk", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    args = p.parse_args()
    source = args.sdk / "tools/make_ui_kit.py"
    spec = importlib.util.spec_from_file_location("sdk_kit", source)
    kit = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(kit)
    kit.GREYS.update(PALETTE)
    kit.THEMES[THEME] = ACCENT
    args.out.mkdir(parents=True, exist_ok=True)
    th = kit.render_kit(str(args.out), THEME)
    kit.render_preview(str(args.out / "preview.png"), th)
    manifest = json.loads((args.out / "kit.json").read_text())
    for asset in manifest["assets"].values():
        with (args.out / asset["file"]).open("rb") as f:
            header = f.read(24)
        assert header[:8] == b"\x89PNG\r\n\x1a\n"
        assert struct.unpack(">II", header[16:24]) == (
            asset["width"], asset["height"] * asset["frames"])
    print("Validated PNG dimensions for", len(manifest["assets"]), "assets")

if __name__ == "__main__":
    main()
