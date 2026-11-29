#!/usr/bin/env python3
"""Lay out ROM-02 controls on one touchscreen 3x3 rotary grid."""
import json,sys
from pathlib import Path
NAMES=["DECAY TIME","LOW FREQ DECAY","DIFFUSION","HI FREQ DAMPING","HI FREQ BANDWIDTH","DETUNE RATE","DETUNE AMT","PRE-DELAY TIME","Mix"]
POSITIONS=[(24,24),(442,24),(860,24),(24,220),(442,220),(860,220),(24,416),(442,416),(860,416)]
def main(path:Path)->None:
 d=json.loads(path.read_text());tabs=d.get("pageData",{}).get("tabs",[])
 if len(tabs)!=1 or tabs[0].get("tabName")!="44KHZ":raise SystemExit("ROM-02 layout requires one 44KHZ page")
 found={}
 for item in tabs[0]["componentDefinition"]["componentsData"]:
  for binding in item.get("handle remapping",{}).get("map",[]):
   value=binding.get("value","")
   if value.startswith("Parameter "):
    try:i=int(value.split()[1])
    except (IndexError,ValueError):continue
    if 0<=i<9:found[i]=item
 if sorted(found)!=list(range(9)):raise SystemExit(f"expected parameters 0..8, got {sorted(found)}")
 for i,(name,pos) in enumerate(zip(NAMES,POSITIONS)):
  item=found[i]
  if item.get("componentData",{}).get("name")!=name:raise SystemExit(f"parameter {i} expected {name}, found {item.get('componentData',{}).get('name')}")
  x,y=pos;item["bounds"]["bounds"]=f"{x} {y} 390 176"
 path.write_text(json.dumps(d,indent=2)+"\n");print("ROM-02 44KHZ touchscreen layout: one page, nine controls, 3x3 grid")
if __name__=="__main__":
 if len(sys.argv)!=2:raise SystemExit("usage: layout_rom02_v01_skin.py TUI.json")
 main(Path(sys.argv[1]))
