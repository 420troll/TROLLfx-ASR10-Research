#!/usr/bin/env python3
"""Lay out the dedicated V0.4 HALL page as four paired rows of equal knobs."""
import json
import sys
from pathlib import Path

EXPECTED = {
    "DECAY TIME": (0, 160, 42),
    "DIFFUSION": (1, 842, 42),
    "LOW FREQ DECAY": (2, 160, 180),
    "HI FREQ DAMPING": (3, 842, 180),
    "DETUNE RATE": (4, 160, 318),
    "DETUNE AMT": (5, 842, 318),
    "PRE-DELAY TIME": (6, 160, 456),
    "Mix": (7, 842, 456),
}

def main(path: Path) -> None:
    data = json.loads(path.read_text())
    tabs = data.get("pageData", {}).get("tabs", [])
    if len(tabs) != 1 or tabs[0].get("tabName") != "HALL":
        raise SystemExit("V0.4 layout requires exactly one HALL page")
    components = tabs[0]["componentDefinition"]["componentsData"]
    by_index = {}
    for item in components:
        bindings = item.get("handle remapping", {}).get("map", [])
        for binding in bindings:
            value = binding.get("value", "")
            if value.startswith("Parameter "):
                try:
                    index = int(value.split()[1])
                except (IndexError, ValueError):
                    continue
                if 0 <= index < 8:
                    by_index[index] = item
    if sorted(by_index) != list(range(8)):
        raise SystemExit(f"V0.4 expected eight bound knobs, found indices {sorted(by_index)}")
    for name, (index, x, y) in EXPECTED.items():
        item = by_index[index]
        if item.get("componentData", {}).get("name") != name:
            raise SystemExit(f"parameter {index} bound to unexpected widget {item.get('componentData', {}).get('name')!r}")
        item["bounds"]["bounds"] = f"{x} {y} 278 107"
    path.write_text(json.dumps(data, indent=2) + "\n")
    print("V0.4 paired rotary layout: 8 HALL controls, 2 columns x 4 rows")

if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: layout_hall_v04_skin.py TUI.json")
    main(Path(sys.argv[1]))
