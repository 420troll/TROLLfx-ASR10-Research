#!/usr/bin/env python3
"""Place the V0.3 HALL controls as four symmetric, paired rotary rows."""
import json
import sys
from pathlib import Path

EXPECTED = {
    "DECAY TIME @ 01": (29, 160, 42),
    "DIFFUSION (HALL)": (65, 842, 42),
    "LOW FREQ DECAY": (64, 160, 180),
    "HI FREQ DAMPING": (66, 842, 180),
    "DETUNE RATE": (67, 160, 318),
    "DETUNE AMT": (68, 842, 318),
    "PRE-DELAY TIME": (69, 160, 456),
    "Mix": (1, 842, 456),
}

def main(path: Path) -> None:
    data = json.loads(path.read_text())
    tabs = data.get("pageData", {}).get("tabs", [])
    if len(tabs) != 1 or tabs[0].get("tabName") != "HALL":
        raise SystemExit("V0.3 layout requires exactly one HALL page")
    components = tabs[0]["componentDefinition"]["componentsData"]
    found = {}
    for item in components:
        name = item.get("componentData", {}).get("name")
        for binding in item.get("handle remapping", {}).get("map", []):
            value = binding.get("value", "")
            if value.startswith("Parameter "):
                index = int(value.split()[1])
                if index in {v[0] for v in EXPECTED.values()}:
                    found[index] = item
    if len(found) != len(EXPECTED):
        raise SystemExit(f"V0.3 expected eight bound knobs, found parameter indices {sorted(found)}")
    for name, (index, x, y) in EXPECTED.items():
        item = found[index]
        if item["componentData"].get("name") != name:
            raise SystemExit(f"V0.3 parameter {index} bound to unexpected widget {item['componentData'].get('name')!r}")
        item["bounds"]["bounds"] = f"{x} {y} 278 107"
    path.write_text(json.dumps(data, indent=2) + "\n")
    print("V0.3 paired rotary layout: 8 controls, 2 columns x 4 evenly spaced rows")

if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: layout_hall_v03_skin.py TUI.json")
    main(Path(sys.argv[1]))
