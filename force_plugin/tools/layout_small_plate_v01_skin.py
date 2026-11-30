#!/usr/bin/env python3
"""Place the two ROM-17 pilot controls on one uncluttered Force page."""
import json, sys
from pathlib import Path
POSITIONS = [(236, 210), (654, 210)]
def main(path: Path) -> None:
    data = json.loads(path.read_text())
    tabs = data.get("pageData", {}).get("tabs", [])
    if len(tabs) != 1 or tabs[0].get("tabName") != "SMALL PLATE":
        raise SystemExit("layout requires exactly one SMALL PLATE page")
    found = {}
    for item in tabs[0]["componentDefinition"]["componentsData"]:
        for binding in item.get("handle remapping", {}).get("map", []):
            value = binding.get("value", "")
            if value.startswith("Parameter "):
                try: index = int(value.split()[1])
                except (IndexError, ValueError): continue
                found[index] = item
    if sorted(found) != [0, 1]:
        raise SystemExit(f"expected exactly parameters 0 and 1, found {sorted(found)}")
    if [found[i].get("componentData", {}).get("name") for i in (0, 1)] != ["DECAY TIME", "Mix"]:
        raise SystemExit("generated skin parameter names do not match the ROM-17 definition")
    for i, (x, y) in enumerate(POSITIONS): found[i]["bounds"]["bounds"] = f"{x} {y} 390 176"
    path.write_text(json.dumps(data, indent=2) + "\n")
    print("SMALL PLATE V0.1 touchscreen layout: one page, two captured controls")
if __name__ == "__main__":
    if len(sys.argv) != 2: raise SystemExit("usage: layout_small_plate_v01_skin.py TUI.json")
    main(Path(sys.argv[1]))
