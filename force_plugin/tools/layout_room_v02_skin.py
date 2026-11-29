#!/usr/bin/env python3
"""Lay out the nine ROOM V0.2 controls as a touchscreen 3x3 rotary grid."""
import json
import sys
from pathlib import Path

NAMES = ["DECAY TIME", "LOW FREQ DECAY", "DIFFUSION", "HI FREQ DAMPING",
         "HI FREQ BANDWIDTH", "DETUNE RATE", "DETUNE AMT", "PRE-DELAY TIME", "Mix"]
POSITIONS = [(24, 24), (442, 24), (860, 24),
             (24, 220), (442, 220), (860, 220),
             (24, 416), (442, 416), (860, 416)]

def main(path: Path) -> None:
    data = json.loads(path.read_text())
    tabs = data.get("pageData", {}).get("tabs", [])
    if len(tabs) != 1 or tabs[0].get("tabName") != "ROOM":
        raise SystemExit("V0.2 layout requires exactly one ROOM page")
    found = {}
    for item in tabs[0]["componentDefinition"]["componentsData"]:
        for binding in item.get("handle remapping", {}).get("map", []):
            value = binding.get("value", "")
            if value.startswith("Parameter "):
                try: index = int(value.split()[1])
                except (IndexError, ValueError): continue
                if 0 <= index < len(NAMES): found[index] = item
    if sorted(found) != list(range(9)):
        raise SystemExit(f"expected parameters 0..8, found {sorted(found)}")
    for index, (name, (x, y)) in enumerate(zip(NAMES, POSITIONS)):
        item = found[index]
        if item.get("componentData", {}).get("name") != name:
            raise SystemExit(f"parameter {index} expected widget {name!r}, got {item.get('componentData', {}).get('name')!r}")
        item["bounds"]["bounds"] = f"{x} {y} 390 176"
    path.write_text(json.dumps(data, indent=2) + "\n")
    print("ROOM V0.2 touchscreen layout: one page, nine controls, 3x3 grid")

if __name__ == "__main__":
    if len(sys.argv) != 2: raise SystemExit("usage: layout_room_v02_skin.py TUI.json")
    main(Path(sys.argv[1]))
