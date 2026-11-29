#!/usr/bin/env python3
"""Focused checks for the touchscreen-first static editor and factory catalog."""
import json
import hashlib
import os
import re
import sys
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
manifest=json.loads((ROOT/"plugin.json").read_text())
if manifest.get("name")=="TROLLfx ASR-10 HALL V0.4 Clean":
    ui=json.loads((ROOT/"ui.json").read_text())
    assert [p["name"] for p in ui["pages"]]==["HALL"]
    controls=ui["pages"][0]["controls"]
    expected=[("DECAY TIME",0),("DIFFUSION",1),("LOW FREQ DECAY",2),
              ("HI FREQ DAMPING",3),("DETUNE RATE",4),("DETUNE AMT",5),
              ("PRE-DELAY TIME",6),("Mix",7)]
    assert [(c["param"],c["widget"]) for c in controls]==[(n,"knob") for n,_ in expected]
    assert manifest["uid"]=="TRV4" and manifest["version"]=="0.4.0"
    source=(ROOT/"src/ASR10FXCollection.cpp").read_text()
    assert "numParams()" in source and "ASR10HallBackend" in source
    assert "factory_edit_slot_" not in source and "request_effect" not in source
    assert "hall_v02_maps::kLfdHighUp" in source and "hall_v02_maps::kDiffusionWrites" in source
    assert "hall_v02_maps::kHfdPairs" in source and "hall_v02_maps::kPredelayWrites" in source
    generated_dir=os.environ.get("TROLLFX_GENERATED_SKIN_DIR")
    if generated_dir:
        generated=Path(generated_dir)
        tui=json.loads((generated/"TUI.json").read_text())
        qlinks=json.loads((generated/"Q-Links.json").read_text())
        tabs=tui["pageData"]["tabs"]
        assert len(tabs)==1 and tabs[0]["tabName"]=="HALL"
        widgets=tabs[0]["componentDefinition"]["componentsData"]
        by_name={w["componentData"].get("name"):w for w in widgets}
        assert set(by_name)=={name for name,_ in expected},set(by_name)
        expected_bounds={name:f"{x} {y} 278 107" for name,x,y in (
            ("DECAY TIME",160,42),("DIFFUSION",842,42),("LOW FREQ DECAY",160,180),
            ("HI FREQ DAMPING",842,180),("DETUNE RATE",160,318),("DETUNE AMT",842,318),
            ("PRE-DELAY TIME",160,456),("Mix",842,456))}
        bindings={}
        for name,widget in by_name.items():
            assert widget["bounds"]["bounds"]==expected_bounds[name]
            for binding in widget["handle remapping"]["map"]:
                match=re.fullmatch(r"Parameter (\d+)",binding["value"])
                if match: bindings[name]=int(match.group(1))
        assert bindings==dict(expected),bindings
        maps=qlinks["Screen Mode Q-Links"]["map"]
        assert len(maps)==1 and all(v==-1 for v in maps[0]["Q-Links"].values())
        assert all(v==-1 for v in qlinks["Program Mode Q-Links"].values())
    print("V0.4 dedicated HALL page, eight controls, exact parameter bindings, and no Q-Link bindings: PASS")
    sys.exit(0)
if manifest.get("name")=="TROLLfx ASR-10 HALL Reverb V0.3":
    ui=json.loads((ROOT/"ui.json").read_text())
    assert [p["name"] for p in ui["pages"]]==["HALL"]
    controls=ui["pages"][0]["controls"]
    expected=[("DECAY TIME @ 01",29),("DIFFUSION (HALL)",65),
              ("LOW FREQ DECAY",64),("HI FREQ DAMPING",66),
              ("DETUNE RATE",67),("DETUNE AMT",68),
              ("PRE-DELAY TIME",69),("Mix",1)]
    assert len(controls)==8
    assert [(c["param"],c["widget"]) for c in controls]==[(name,"knob") for name,_ in expected]
    assert manifest["uid"]=="TRV3" and manifest["version"]=="0.3.0"
    source=(ROOT/"src/ASR10FXCollection.cpp").read_text()
    assert "backend_.set_mix(get(Wet) / 100.0f" in source
    assert source.count("backend_.set_mix(")==1
    assert "getInt(hall_decay_full_range_parameter_index_)!=40" not in source
    generated_dir=os.environ.get("TROLLFX_GENERATED_SKIN_DIR")
    if generated_dir:
        generated=Path(generated_dir)
        tui=json.loads((generated/"TUI.json").read_text())
        qlinks=json.loads((generated/"Q-Links.json").read_text())
        tabs=tui["pageData"]["tabs"]
        assert len(tabs)==1 and tabs[0]["tabName"]=="HALL"
        widgets=tabs[0]["componentDefinition"]["componentsData"]
        by_name={w["componentData"].get("name"):w for w in widgets}
        assert set(by_name)=={name for name,_ in expected},set(by_name)
        expected_bounds={"DECAY TIME @ 01":"160 42 278 107","DIFFUSION (HALL)":"842 42 278 107",
            "LOW FREQ DECAY":"160 180 278 107","HI FREQ DAMPING":"842 180 278 107",
            "DETUNE RATE":"160 318 278 107","DETUNE AMT":"842 318 278 107",
            "PRE-DELAY TIME":"160 456 278 107","Mix":"842 456 278 107"}
        bindings={}
        for name,widget in by_name.items():
            assert widget["bounds"]["bounds"]==expected_bounds[name]
            for entry in widget["handle remapping"]["map"]:
                match=re.fullmatch(r"Parameter (\d+)",entry["value"])
                if match: bindings[name]=int(match.group(1))
        assert bindings==dict(expected),bindings
        maps=qlinks["Screen Mode Q-Links"]["map"]
        assert len(maps)==1 and all(v==-1 for v in maps[0]["Q-Links"].values())
        assert all(v==-1 for v in qlinks["Program Mode Q-Links"].values())
    print("V0.3 HALL paired touchscreen knobs, insert mix, parameter bindings, and provisional LFD path: PASS")
    sys.exit(0)
if manifest.get("name")=="TROLLfx ASR-10 Test V0.2":
    ui=json.loads((ROOT/"ui.json").read_text())
    assert [p["name"] for p in ui["pages"]]==["HALL"]
    controls=ui["pages"][0]["controls"]
    assert len(controls)==16
    expected={"DECAY TIME @ 01","LOW FREQ DECAY","DIFFUSION (HALL)","HI FREQ DAMPING",
              "DETUNE RATE","DETUNE AMT","PRE-DELAY TIME","Wet / Dry","Host Bypass",
              "Input Gain","Output Gain"}
    params={c["param"] for c in controls if isinstance(c,dict) and "param" in c}
    assert params==expected,params
    assert any(c.get("text","").startswith("HI FREQ BANDWIDTH 0-99") for c in controls if isinstance(c,dict))
    source=(ROOT/"src/ASR10FXCollection.cpp").read_text()
    assert "hall_v02_maps::kDiffusionWrites" in source and "set_hall_register_group" in source
    generated_dir=os.environ.get("TROLLFX_GENERATED_SKIN_DIR")
    if generated_dir:
        generated=Path(generated_dir)
        tui=json.loads((generated/"TUI.json").read_text())
        qlinks=json.loads((generated/"Q-Links.json").read_text())
        tabs=tui["pageData"]["tabs"]
        maps=qlinks["Screen Mode Q-Links"]["map"]
        assert len(tabs)==len(maps)==1 and tabs[0]["tabName"]=="HALL"
        components=tabs[0]["componentDefinition"]["componentsData"]
        names=[x["componentData"].get("name") for x in components]
        for name in expected-{"Wet / Dry","Host Bypass","Input Gain","Output Gain"}:
            assert name in names,(name,names)
        bindings={}
        for entry in components:
            name=entry["componentData"].get("name")
            for binding in entry.get("handle remapping",{}).get("map",[]):
                match=re.fullmatch(r"Parameter (\d+)",str(binding.get("value","")))
                if match: bindings[name]=int(match.group(1))
        expected_bindings={"DECAY TIME @ 01":29,"LOW FREQ DECAY":64,"DIFFUSION (HALL)":65,
            "HI FREQ DAMPING":66,"DETUNE RATE":67,"DETUNE AMT":68,"PRE-DELAY TIME":69,
            "Wet / Dry":1,"Host Bypass":4,"Input Gain":2,"Output Gain":3}
        assert bindings==expected_bindings,(bindings,expected_bindings)
    print("V0.2 one-page HALL touchscreen, all eight labeled controls, parameter bindings, and host controls: PASS")
    sys.exit(0)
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
assert all(isinstance(c.get("visibleWhen"),dict)
           for c in ui["pages"][1]["controls"][1:12] if isinstance(c,dict) and c.get("param"))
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
assert main["controls"][1]=={"param":"FX Slot","widget":"slider","overlay":"menu"}
assert main["controls"][2]=="empty"
assert [main["controls"][i]["param"] for i in (3,4)]==["Wet / Dry","Host Bypass"]
assert [main["controls"][i]["param"] for i in (5,6)]==["Input Gain","Output Gain"]
assert all(main["controls"][i]=="empty" for i in range(7,16))
assert effect["controls"][0]=={"widget":"text","text":"ACTIVE FX EDIT"}
assert effect["controls"][1]=={"param":"DECAY TIME @ 01","widget":"knob","overlay":"knob","visibleWhen":{"param":"FX Slot","index":0}}
assert effect["controls"][2]=={"widget":"text","text":"HALL DECAY 0-99","visibleWhen":{"param":"FX Slot","index":0}}
assert effect["controls"][3]=={"param":"EDIT BANK","widget":"knob","visibleWhen":{"param":"BANK SELECT ON","choice":"On"}}
assert [effect["controls"][i]["param"] for i in range(4,12)]==[f"EDIT SLOT {i}" for i in range(1,9)]
assert all(effect["controls"][i]["visibleWhen"]=={"param":f"SLOT {i-3} ON","choice":"On"} for i in range(4,12))
assert all(effect["controls"][i]=="empty" for i in range(12,16))

expected_skin_widgets={
    "MAIN":["text 0","FX Slot","Wet / Dry","Host Bypass","Input Gain","Output Gain"],
    "EFFECT":["text 0","DECAY TIME @ 01","text 2","EDIT BANK"]+[f"EDIT SLOT {i}" for i in range(1,9)],
}
expected_widget_parameters={
    "MAIN":[("FX Slot",0),("Wet / Dry",1),("Host Bypass",4),
            ("Input Gain",2),("Output Gain",3)],
    "EFFECT":[("DECAY TIME @ 01",29),("EDIT BANK",54)]+[(f"EDIT SLOT {i}",45+i) for i in range(1,9)],
}
expected_qmaps=([-1]*16,[-1]*16)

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
    program_map=qlinks["Program Mode Q-Links"]
    assert set(program_map)=={f"Q-Link {number}" for number in range(1,17)},(source_label,program_map)
    assert all(value==-1 for value in program_map.values()),(source_label,program_map)

    for tab in tabs:
        page=tab["tabName"]
        components=tab.get("componentDefinition",{}).get("componentsData",[])
        names=[entry["componentData"].get("name") for entry in components]
        assert names==expected_skin_widgets[page],(source_label,page,names)
        bound=[]
        for entry in components:
            bounds=entry.get("bounds",{})
            name=entry["componentData"].get("name")
            expected_handle=None
            if page=="EFFECT" and name in ("DECAY TIME @ 01","text 2"): expected_handle="IndexedEnabling/0/50/Parameter 0"
            elif page=="EFFECT" and name=="EDIT BANK": expected_handle="IndexedEnabling/1/2/Parameter 63"
            elif page=="EFFECT" and name and name.startswith("EDIT SLOT "): expected_handle=f"IndexedEnabling/1/2/Parameter {54+int(name.rsplit(" ",1)[1])}"
            handles=bounds.get("additionalInvalidatingHandles",[])
            assert handles==([expected_handle] if expected_handle else []),(source_label,page,name,handles)
            for mapping in entry.get("handle remapping",{}).get("map",[]):
                match=re.fullmatch(r"Parameter (\d+)",str(mapping.get("value","")))
                if match:
                    bound.append((name,int(match.group(1))))
        assert bound==expected_widget_parameters[page],(source_label,page,bound)

    # Touch widgets bind directly to stable host indices, including the
    # existing dynamic bank and all eight selector slots.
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
    assert final_tui_sha=="53ff59094add56cfae17747ade4274126f1d05b666be3bc4309b796497e36517", final_tui_sha
    assert qlinks_sha=="227a7a8cff63e0a1bc11b80acd784b52104f81c631c855fc96348e6db193d60a", qlinks_sha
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
    assert fx["componentData"]["type"]=="sliderPanelWide"
    assert fx["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 0"}]
    effect_components=tabs[1]["componentDefinition"]["componentsData"]
    hall=next(c for c in effect_components if c["componentData"]["name"]=="DECAY TIME @ 01")
    assert hall["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 29"}]
    assert hall["componentData"]["type"]=="knobParameterWide"
    assert hall["bounds"]["bounds"]=="23 88 598 160"
    assert hall["bounds"]["additionalInvalidatingHandles"]==["IndexedEnabling/0/50/Parameter 0"]
    hall_label=next(c for c in effect_components if c["componentData"].get("data",{}).get("text")=="HALL DECAY 0-99")
    assert hall_label["bounds"]["bounds"]=="663 128 278 64"
    assert hall_label["bounds"]["additionalInvalidatingHandles"]==["IndexedEnabling/0/50/Parameter 0"]
    edit_widgets={c["componentData"]["name"]:c for c in effect_components
                  if c["componentData"].get("name","").startswith("EDIT SLOT") or
                  c["componentData"].get("name")=="EDIT BANK"}
    assert set(edit_widgets)=={"EDIT BANK",*(f"EDIT SLOT {i}" for i in range(1,9))}
    for slot in range(1,9):
        widget=edit_widgets[f"EDIT SLOT {slot}"]
        assert widget["handle remapping"]["map"]==[{"key":"Data","value":f"Parameter {45+slot}"}]
        x=23+((slot-1)%4)*320; y=272+((slot-1)//4)*174
        assert widget["bounds"]["bounds"]==f"{x} {y} 278 154"
        assert widget["componentData"]["type"]=="knobControlCompact"
        assert widget["bounds"]["additionalInvalidatingHandles"]==[f"IndexedEnabling/1/2/Parameter {54+slot}"]
    assert edit_widgets["EDIT BANK"]["handle remapping"]["map"]==[{"key":"Data","value":"Parameter 54"}]
    assert edit_widgets["EDIT BANK"]["bounds"]["bounds"]=="983 88 278 154"
    assert edit_widgets["EDIT BANK"]["bounds"]["additionalInvalidatingHandles"]==["IndexedEnabling/1/2/Parameter 63"]
    definitions={x["key"]:x["value"] for x in tui["pageData"]["componentDefinitions"]["localComponentDefinitions"]}
    menu_slider=definitions["sliderPanelWide"]
    generic_menu=definitions["sliderWithFocusMenu"]
    assert menu_slider["actions"]==generic_menu["actions"]
    assert any(action.get("handler")=="Show Overlay" and action.get("additionalData")=="menu overlay"
               for action in menu_slider["actions"])
    menu_child=next(c for c in menu_slider["componentsData"] if c["componentData"].get("type")=="Slider")
    assert menu_child["bounds"]["bounds"]=="15 15 568 130"
    assert not any(c["componentData"].get("type")=="Knob" for c in menu_slider["componentsData"])
    assert all(key in definitions for key in ("sliderPanelWide","sliderWithFocusMenu","faderPanelWide"))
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
    compact=definitions["knobControlCompact"]
    compact_knob=next(c for c in compact["componentsData"] if c["componentData"].get("type")=="Knob")
    assert compact_knob["bounds"]["bounds"]=="87 2 104 104"
    assert compact["actions"]==definitions["knobUni"]["actions"]
    assert all(key in definitions for key in ("sliderPanelWide","sliderWithFocusMenu","faderPanelWide","knobParameterWide","knobControlLarge","toggleControlLarge","knobControlCompact"))
    print(f"generated touchscreen package {summary}: final TUI SHA256 {final_tui_sha}, all-Q-unassigned Q-Links SHA256 {qlinks_sha}: PASS")
print("50 effect labels, 594 descriptors, 19 verified routes and static MAIN/EFFECT source layout: PASS")
