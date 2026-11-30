#!/usr/bin/env python3
"""Validate the SDK-generated two-page ROM-17 touchscreen layout."""
import json, sys
from pathlib import Path
EXPECTED = {
    "REVERB": {0:"DECAY TIME",1:"PREDELAY TIME",2:"HF DAMPING",3:"HF BANDWIDTH",
               4:"DIFFUS1",5:"DIFFUS2",6:"DECAY DEFINITION",12:"Mix"},
    "EARLY": {7:"ER LEV 1",8:"ER LEV 2",9:"ER LEV 3",10:"ER LEV 4",11:"L/R BALANCE"},
}
def controls(tab):
    found={}
    for item in tab.get("componentDefinition",{}).get("componentsData",[]):
        for binding in item.get("handle remapping",{}).get("map",[]):
            value=binding.get("value","")
            if value.startswith("Parameter "):
                try: index=int(value.split()[1])
                except (IndexError,ValueError): continue
                found[index]=item
    return found
def main(path:Path)->None:
    data=json.loads(path.read_text()); tabs=data.get("pageData",{}).get("tabs",[])
    if [tab.get("tabName") for tab in tabs] != list(EXPECTED):
        raise SystemExit("generated skin must have REVERB and EARLY pages in order")
    for tab in tabs:
        found=controls(tab); expected=EXPECTED[tab["tabName"]]
        if set(found)!=set(expected): raise SystemExit(f"{tab['tabName']} parameter bindings differ: {sorted(found)}")
        for index,name in expected.items():
            actual=found[index].get("componentData",{}).get("name")
            if actual!=name: raise SystemExit(f"parameter {index} label mismatch: {actual!r} != {name!r}")
        bounds=[c.get("bounds",{}).get("bounds","") for c in found.values()]
        if len(bounds)!=len(set(bounds)): raise SystemExit(f"overlapping default SDK bounds on {tab['tabName']}")
    print("SMALL PLATE V0.2 touchscreen layout: two pages, all 13 parameters visible, unique widget bounds")
if __name__=="__main__":
    if len(sys.argv)!=2: raise SystemExit("usage: layout_small_plate_v01_skin.py TUI.json")
    main(Path(sys.argv[1]))
