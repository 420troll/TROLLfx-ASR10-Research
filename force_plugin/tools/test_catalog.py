#!/usr/bin/env python3
"""Focused checks for factory labels, V4 metadata and V4.1 routed Q-Link maps."""
import json
import os
import re
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
effects=json.loads((ROOT/"effects.json").read_text())
assert len(effects)==50 and [x["slot"] for x in effects]==list(range(1,51))
catalog=(ROOT.parent/"docs/ASR10_ROM_EFFECT_CATALOG.md").read_text()
expected=[(int(n),name.strip()) for n,name in re.findall(r'^\|\s*(\d{2})\s*\|\s*([^|]+?)\s*\|',catalog,re.M)]
expected=[x for x in expected if 1<=x[0]<=50]
assert [(x["slot"],x["name"]) for x in effects]==expected
ui=json.loads((ROOT/"ui.json").read_text())
assert ui["kit"]["theme"]=="cyan" and "backgroundImage" not in ui
assert [p["name"] for p in ui["pages"]]==["MAIN","EFFECT"]
assert all(len(p["controls"])==16 for p in ui["pages"])
src=(ROOT/"src/ASR10FXCollection.cpp").read_text()
header=(ROOT.parent/"include/trollfx/es5510_factory_editor_v04.hpp").read_text()
provider=(ROOT/"src/ES5510FactoryPackageProvider.cpp").read_text()
for slot,name in expected: assert f'"{slot:02d} {name}"' in header
assert "TROLLfx_GetProductionFactoryPackageProvider()" in src and "backend_.set_verified_parameter" in src
assert "parameterChanged(int index" in src and "v4_control_changed_" in src
assert "append_verified_parameters(d)" in provider
registry=json.loads((ROOT.parent/"docs/ASR10_FACTORY_EDITOR_REGISTRY_V04.json").read_text())
assert registry["documented_parameter_count"]==594 and registry["runtime_ready_control_count"]==19
main,effect=ui["pages"]
assert [main["controls"][i]["param"] for i in (4,5,6)]==["FX Slot","Wet / Dry","Host Bypass"]
assert [main["controls"][i]["param"] for i in (8,9)]==["Input Gain","Output Gain"]
assert all(main["controls"][i]=="empty" for i in range(10,16))
assert effect["controls"][0]=={"widget":"text","text":"HALL REVERB / SLOT 01"}
assert effect["controls"][4]["param"]=="DECAY TIME @ 01"
assert effect["controls"][4]["visibleWhen"]=={"param":"FX Slot","index":0}
assert effect["controls"][5]=={"widget":"text","text":"HALL DECAY 0-99","visibleWhen":{"param":"FX Slot","index":0}}
assert all(effect["controls"][i]=="empty" for i in range(6,16))
assert not any(isinstance(c,dict) and ("EDIT SLOT" in c or "BUS" in c)
               for page in ui["pages"] for c in page["controls"])
release_skin=ROOT/"dist"/"TROLLfx - VST - ASR10 FX Collection"/"Plugin Skins"
if release_skin.is_dir():
    # Checked-in dist may be a historical/rollback skin. Candidate release
    # validation compares generated output with this source UI separately.
    manifest=ROOT/"dist"/"TROLLfx - VST - ASR10 FX Collection"/"release-manifest.json"
    if manifest.is_file():
        state=json.loads(manifest.read_text())
        if state.get("source_inputs_sha256")=="CURRENT_SOURCE":
            tui=json.loads((release_skin/"TUI.json").read_text())
            qlinks=json.loads((release_skin/"Q-Links.json").read_text())
            tabs=tui["pageData"]["tabs"]; maps=qlinks["Screen Mode Q-Links"]["map"]
            assert len(tabs)==len(maps)==2
            assert [t["tabName"] for t in tabs]==["MAIN","EFFECT"]
            assert [maps[0]["Q-Links"][f"Q-Link {n}"] for n in range(1,5)]==[0,1,2,3]
            assert all(maps[0]["Q-Links"][f"Q-Link {n}"]==-1 for n in range(5,17))
            assert maps[1]["Q-Links"]["Q-Link 1"]==29
            assert all(maps[1]["Q-Links"][f"Q-Link {n}"]==-1 for n in range(2,17))
generated_dir=os.environ.get("TROLLFX_GENERATED_SKIN_DIR")
if generated_dir:
    generated=Path(generated_dir)
    tui=json.loads((generated/"TUI.json").read_text())
    qlinks=json.loads((generated/"Q-Links.json").read_text())
    tabs=tui["pageData"]["tabs"];maps=qlinks["Screen Mode Q-Links"]["map"]
    assert [t["tabName"] for t in tabs]==["MAIN","EFFECT"] and len(maps)==2
    locked=([0,1,2,3]+[-1]*12,[29]+[-1]*15)
    assert [[maps[i]["Q-Links"][f"Q-Link {n}"] for n in range(1,17)] for i in range(2)]==[list(x) for x in locked]
    main_components=tabs[0]["componentDefinition"]["componentsData"]
    bypass=next(c for c in main_components if c["componentData"]["name"]=="Host Bypass")
    assert bypass["componentData"]["type"]=="toggle"
    assert bypass["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 4"}]
    assert bypass["bounds"]["bounds"]=="663 196 278 107"
    main_by_name={c["componentData"]["name"]:c for c in main_components}
    for name,bounds in (("FX Slot","23 196 278 107"),("Wet / Dry","343 196 278 107"),
                        ("Input Gain","23 346 278 107"),("Output Gain","343 346 278 107")):
        assert main_by_name[name]["bounds"]["bounds"]==bounds
    effect_components=tabs[1]["componentDefinition"]["componentsData"]
    hall=next(c for c in effect_components if c["componentData"]["name"]=="DECAY TIME @ 01")
    assert hall["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 29"}]
    assert hall["bounds"]["bounds"]=="23 196 278 107"
    assert hall["bounds"].get("additionalInvalidatingHandles")==["IndexedEnabling/0/50/Parameter 0"]
    hall_label=next(c for c in effect_components if c["componentData"].get("data",{}).get("text")=="HALL DECAY 0-99")
    assert hall_label["bounds"]["bounds"]=="343 196 278 107"
    assert hall_label["bounds"].get("additionalInvalidatingHandles")==["IndexedEnabling/0/50/Parameter 0"]
    print("generated SDK TUI/Q-Links: fixed MAIN/EFFECT, conditional HALL UI, locked Q-link maps: PASS")
print("50 effect labels, 594 descriptors, 19 verified routes and static MAIN/EFFECT source layout: PASS")
