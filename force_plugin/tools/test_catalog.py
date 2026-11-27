#!/usr/bin/env python3
"""Focused checks for factory labels, V4 metadata and V4.1 routed Q-Link maps."""
import json
import hashlib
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
assert all(not (isinstance(c,dict) and "visibleWhen" in c)
           for page in ui["pages"] for c in page["controls"])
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
assert main["controls"][1]=={"param":"FX Slot","widget":"fader","overlay":"menu"}
assert main["controls"][2]=="empty"
assert [main["controls"][i]["param"] for i in (3,4)]==["Wet / Dry","Host Bypass"]
assert [main["controls"][i]["param"] for i in (5,6)]==["Input Gain","Output Gain"]
assert all(main["controls"][i]=="empty" for i in range(7,16))
assert effect["controls"][0]=={"widget":"text","text":"HALL REVERB"}
assert effect["controls"][1]=={"param":"DECAY TIME @ 01","widget":"knob","overlay":"knob"}
assert effect["controls"][2]=={"widget":"text","text":"HALL DECAY 0-99"}
assert effect["controls"][4]=={"param":"EDIT SLOT 4","widget":"knob","overlay":"knob"}
assert all(effect["controls"][i]=="empty" for i in (3,*range(5,16)))
assert not any(isinstance(c,dict) and ("EDIT SLOT" in c or "BUS" in c)
               for page in ui["pages"] for c in page["controls"])

expected_skin_widgets={
    "MAIN":["text 0","FX Slot","Wet / Dry","Host Bypass","Input Gain","Output Gain"],
    "EFFECT":["text 0","DECAY TIME @ 01","text 2","EDIT SLOT 4"],
}
expected_widget_parameters={
    "MAIN":[("FX Slot",0),("Wet / Dry",1),("Host Bypass",4),
            ("Input Gain",2),("Output Gain",3)],
    "EFFECT":[("DECAY TIME @ 01",29),("EDIT SLOT 4",49)],
}
expected_qmaps=([0,1,2,3]+[-1]*12,[29,-1,-1,49]+[-1]*12)

def validate_generated_skin(tui_path,qlinks_path,source_label):
    tui=json.loads(Path(tui_path).read_text())
    qlinks=json.loads(Path(qlinks_path).read_text())
    tabs=tui["pageData"]["tabs"]
    maps=qlinks["Screen Mode Q-Links"]["map"]
    assert [tab["tabName"] for tab in tabs]==["MAIN","EFFECT"],(source_label,[x["tabName"] for x in tabs])
    assert len(tabs)==len(maps)==2,(source_label,len(tabs),len(maps))
    actual_qmaps=[]
    for tab_index,qmap in enumerate(maps):
        rows=qmap["Q-Links"]
        assert set(rows)=={f"Q-Link {number}" for number in range(1,17)},(source_label,rows)
        actual_qmaps.append([rows[f"Q-Link {number}"] for number in range(1,17)])
    assert tuple(actual_qmaps)==expected_qmaps,(source_label,actual_qmaps)

    for tab in tabs:
        page=tab["tabName"]
        components=tab.get("componentDefinition",{}).get("componentsData",[])
        names=[entry["componentData"].get("name") for entry in components]
        assert names==expected_skin_widgets[page],(source_label,page,names)
        bound=[]
        for entry in components:
            bounds=entry.get("bounds",{})
            assert "additionalInvalidatingHandles" not in bounds,(source_label,page,entry["componentData"].get("name"))
            name=entry["componentData"].get("name")
            for mapping in entry.get("handle remapping",{}).get("map",[]):
                match=re.fullmatch(r"Parameter (\d+)",str(mapping.get("value","")))
                if match:
                    bound.append((name,int(match.group(1))))
        assert bound==expected_widget_parameters[page],(source_label,page,bound)

    # The fixed EDIT SLOT 4 widget is editable only when the selected bank has
    # a verified route. Unsupported selections show this text and reject edits.
    assert 'out = "NO VERIFIED CONTROL"' in src
    assert "if (!control || control->point_count == 0" in src
    native_tests=(ROOT.parent/"tools/force_simulator/tests/test_native_integration.py").read_text()
    assert "test_vst2_unmapped_edit_slot4_is_display_only_and_rejects_changes" in native_tests
    return {"pages":len(tabs),"bound_widgets":sum(map(len,expected_widget_parameters.values())),
            "qmaps":actual_qmaps}

release_skin=ROOT/"dist"/"TROLLfx - VST - ASR10 FX Collection"/"Plugin Skins"
if release_skin.is_dir():
    # Checked-in dist may be a historical/rollback skin. Candidate release
    # validation compares generated output with this source UI separately.
    manifest=ROOT/"dist"/"TROLLfx - VST - ASR10 FX Collection"/"release-manifest.json"
    if manifest.is_file():
        state=json.loads(manifest.read_text())
        if state.get("source_inputs_sha256")=="CURRENT_SOURCE":
            validate_generated_skin(release_skin/"TUI.json",release_skin/"Q-Links.json","current release package")
generated_dir=os.environ.get("TROLLFX_GENERATED_SKIN_DIR")
if generated_dir:
    generated=Path(generated_dir)
    final_tui_sha=hashlib.sha256((generated/"TUI.json").read_bytes()).hexdigest()
    qlinks_sha=hashlib.sha256((generated/"Q-Links.json").read_bytes()).hexdigest()
    assert final_tui_sha=="7c067be5363a3df39e2427f94882553682abb05b9bdad49a5989df147dd98ee9", final_tui_sha
    assert qlinks_sha=="d3ba66f9a515048e7a85930450fd68d230c56272356ef4d57eeb0b4e3cf0ade5", qlinks_sha
    summary=validate_generated_skin(generated/"TUI.json",generated/"Q-Links.json","SDK-generated package")
    tui=json.loads((generated/"TUI.json").read_text())
    qlinks=json.loads((generated/"Q-Links.json").read_text())
    tabs=tui["pageData"]["tabs"];maps=qlinks["Screen Mode Q-Links"]["map"]
    main_components=tabs[0]["componentDefinition"]["componentsData"]
    bypass=next(c for c in main_components if c["componentData"]["name"]=="Host Bypass")
    assert bypass["componentData"]["type"]=="toggleControlLarge"
    assert bypass["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 4"}]
    assert bypass["bounds"]["bounds"]=="503 310 278 220"
    main_by_name={c["componentData"]["name"]:c for c in main_components}
    for name,bounds in (("FX Slot","23 92 598 160"),("Wet / Dry","663 92 598 160"),
                        ("Input Gain","23 310 278 220"),("Output Gain","983 310 278 220")):
        assert main_by_name[name]["bounds"]["bounds"]==bounds
    fx=main_by_name["FX Slot"]
    assert fx["componentData"]["type"]=="faderPanelWide"
    assert fx["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 0"}]
    effect_components=tabs[1]["componentDefinition"]["componentsData"]
    hall=next(c for c in effect_components if c["componentData"]["name"]=="DECAY TIME @ 01")
    assert hall["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 29"}]
    assert hall["componentData"]["type"]=="knobParameterWide"
    assert hall["bounds"]["bounds"]=="343 92 598 160"
    assert "additionalInvalidatingHandles" not in hall["bounds"]
    hall_label=next(c for c in effect_components if c["componentData"].get("data",{}).get("text")=="HALL DECAY 0-99")
    assert hall_label["bounds"]["bounds"]=="983 92 278 160"
    assert "additionalInvalidatingHandles" not in hall_label["bounds"]
    bank=next(c for c in effect_components if c["componentData"]["name"]=="EDIT SLOT 4")
    assert bank["componentData"]["type"]=="parameterReadoutWide"
    assert bank["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 49"}]
    assert bank["bounds"]["bounds"]=="23 320 598 180"
    readout=next(x["value"] for x in tui["pageData"]["componentDefinitions"]["localComponentDefinitions"]
                 if x["key"]=="parameterReadoutWide")
    assert readout["ignoreMousePresses"] is True and readout["actions"]==[]
    assert [c["componentData"]["type"] for c in readout["componentsData"]]==["Label","Label"]
    assert [c["componentData"]["data"]["type"] for c in readout["componentsData"]]==["Name","Value"]
    assert [c["bounds"]["bounds"] for c in readout["componentsData"]]==["104 12 470 36","104 52 470 42"]
    assert all(c["componentData"]["type"]!="Knob" for c in readout["componentsData"])
    bank_value=next(c for c in readout["componentsData"]
                    if c["componentData"].get("type")=="Label"
                    and c["componentData"].get("data",{}).get("type")=="Value")
    assert bank_value["bounds"]["bounds"]=="104 52 470 42"
    definitions={x["key"]:x["value"] for x in tui["pageData"]["componentDefinitions"]["localComponentDefinitions"]}
    wide_fader=definitions["faderPanelWide"]
    fx_value=next(c for c in wide_fader["componentsData"]
                  if c["componentData"].get("type")=="Label"
                  and c["componentData"].get("data",{}).get("type")=="Value")
    assert fx_value["bounds"]["bounds"]=="300 8 280 38"
    hall_profile=definitions["knobParameterWide"]
    hall_name=next(c for c in hall_profile["componentsData"]
                   if c["componentData"].get("type")=="Label"
                   and c["componentData"].get("data",{}).get("type")=="Name")
    assert hall_name["bounds"]["bounds"]=="168 24 410 38"
    assert hall_profile["actions"]==definitions["knobUni"]["actions"]
    assert all(key in definitions for key in ("faderPanelWide","knobParameterWide","knobControlLarge","toggleControlLarge"))
    print(f"generated SDK package {summary}: final TUI SHA256 {final_tui_sha}, Q-Links SHA256 {qlinks_sha}: PASS")
print("50 effect labels, 594 descriptors, 19 verified routes and static MAIN/EFFECT source layout: PASS")
