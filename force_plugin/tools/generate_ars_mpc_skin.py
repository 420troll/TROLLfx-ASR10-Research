#!/usr/bin/env python3
"""Conditional native TUI: fixed per-ROM bindings, six reusable tabs.
Preserve SDK ordered-pair writer (duplicate version fields are intentional).
"""
import argparse
import copy
import json
import sys
from pathlib import Path
from make_retro_asr_kit import PALETTE, ACCENT, THEME

PAGES=("SELECT","MIXER","MOD","TIME","TONE","MORE")
def group(slot, key):
    if key=="variation":return "SELECT"
    if key.startswith(("bus","send")) or "mix" in key or key in ("dry","dry_level"):return "MIXER"
    if slot in (4,5):return "TIME"
    if slot==37 and key=="feedback":return "TIME"
    if any(x in key for x in ("delay","ddl","dly","decay","diffusion","damp","bandwidth","predelay","early","detune")):return "TIME"
    if any(x in key for x in ("chorus","phase","flange","flanger","rotor","rotary","vibrato","tremolo","pitch","notch","sample_hold","speed","inertia")):return "MOD"
    if slot in (6,7,8,9,33,34,35,36,37,38,39,40,41) and (key in ("rate","width","center","depth","feedback") or key.startswith(("voice","rate","width","center","pan","fine","coarse"))):
        return "MOD" if not (slot==37 and key=="feedback") else "TIME"
    if any(x in key for x in ("eq","freq","cutoff","filter","lowpass","highpass","bass","treble","resonance")):return "TONE"
    return "MORE"

def human_label(slot,key):
    common={"variation":"Factory Variation","send1":"Bus 1 Send","send2":"Bus 2 Send","send3":"Bus 3 Send",
        "lf_decay":"Low Frequency Decay","low_freq_decay":"Low Frequency Decay",
        "hf_damping":"High Frequency Damping","hi_freq_damping":"High Frequency Damping",
        "hf_bandwidth":"High Frequency Bandwidth","detune_amt":"Detune Amount",
        "decay":"Decay Time","phase_fb":"Phaser Feedback","predelay":"Pre-Delay",
        "delay_l":"Delay Time Left","delay_r":"Delay Time Right",
        "delay2_l":"Bus 2 Delay Left","delay2_r":"Bus 2 Delay Right",
        "feedback2":"Bus 2 Feedback","bus1":"Bus 1 Mix","bus2":"Bus 2 Mix","bus3":"Bus 3 Mix"}
    return common.get(key,key.replace("_"," ").title())
 
def main():
    ap=argparse.ArgumentParser()
    for name in ("sdk","params","out"):ap.add_argument("--"+name,required=True,type=Path)
    a=ap.parse_args()
    sys.path.insert(0,str(a.sdk/"tools"))
    import gen_ui as g
    import make_ui_kit as kit
    kit.GREYS.update(PALETTE);kit.THEMES[THEME]=ACCENT
    a.out.mkdir(parents=True,exist_ok=True)
    kit.render_kit(str(a.out),THEME,quiet=True)
    kit.render_preview(str(a.out/"preview.png"),kit.make_theme(THEME),quiet=True)
    raw=json.loads(a.params.read_text())
    params=g.load_params(str(a.params))
    if len(params)!=len(raw["params"]):raise ValueError("parameter count mismatch")
    effect=params[0]
    if effect.name!="Effect" or not effect.choices or len(effect.choices)!=50:raise ValueError("50-choice effect selector required")
    style=dict(g.DEFAULT_STYLE,background=PALETTE["bg"],accent=ACCENT,text=PALETTE["textOn"],muted="ff929d87")
    # Generate reusable widget definitions with the SDK's exact component format.
    assets=json.loads((a.out/"kit.json").read_text())["assets"]
    defs=[]
    for kind in ("knobUni","knobBi","knobUniMenu","faderUni","faderBi"):
        bi="Bi" in kind; overlay="menu overlay" if kind.endswith("Menu") else ("knob overlay bipolar" if bi else "knob overlay")
        if kind.startswith("fader"):
            comp=g.fader_component(style,overlay,"fader_h_bi.png" if bi else "fader_h_uni.png",127)
        else:
            comp=g.knob_component(style,overlay,("knob_bi.png" if bi else "knob_uni.png",127,90),127,bipolar=bi)
        defs.append((kind,comp))
    defs.extend([("knob overlay",g.overlay_component("KnobOverlay",g.knob_overlay_data(False),style["background"])),
        ("knob overlay bipolar",g.overlay_component("KnobOverlay",g.knob_overlay_data(True),style["background"])),
        ("menu overlay",g.overlay_component("MenuOverlay",g.menu_overlay_data(),style["background"]))])
    by={slot:{page:[] for page in PAGES} for slot in range(1,51)}
    counts=0
    for p in params[1:]:
        # Stable registration names are machine keys; human labels are drawn separately below.
        slot_s,sep,key=p.name.partition("_")
        if not sep or not slot_s.isdigit() or int(slot_s) not in by:raise ValueError("unexpected parameter "+p.name)
        slot=int(slot_s);bipolar=key.endswith("~");key=key.rstrip("~");page=group(slot,key);by[slot][page].append((p,key,bipolar))
        if key!="variation" and not key.startswith("send"):counts+=1
    if counts!=682:raise ValueError("expected 682 effect controls, got "+str(counts))
    # All 50 alternatives share positions; IndexedEnabling makes exactly one visible.
    # Up to 12 controls plus permanent effect selection; overflow goes to sub-tabs.
    tabs=[];seen=set()
    for pi,page in enumerate(PAGES):
        chunks=max(1,max((len(by[s][page])+11)//12 for s in by))
        if chunks>8:raise ValueError("too many sub-tabs")
        for sub in range(chunks):
            children=[]
            def add(p,bounds,definition,slot=None):
                invalid=None if slot is None else ["IndexedEnabling/%d/50/Parameter 0"%(slot-1)]
                children.append(g.entry(p.name,definition,g.obj(("version",1),("handleName","Data")),bounds,
                    "Yes","Hide","Always",remap=[("Data",p.handle)],invalidating=invalid))
            add(effect,"23 12 278 107","knobUniMenu")
            if page!="SELECT":
                for slot in by:
                    for p,key,bipolar in by[slot]["SELECT"]:
                        add(p,"343 12 278 107","knobUniMenu",slot)
            for slot in by:
                for pos,(p,key,bipolar) in enumerate(by[slot][page][sub*12:(sub+1)*12]):
                    row,col=divmod(pos,4)
                    # Native widget has its own name/value label; strip machine prefix
                    # by adding a static descriptive caption above the widget where possible.
                    bounds="%d %d 278 107"%(23+320*col,165+150*row)
                    kind="knobUniMenu" if key=="variation" else (
                        ("faderBi" if bipolar else "faderUni") if page=="MIXER" else ("knobBi" if bipolar else "knobUni"))
                    # Static human captions in each per-parameter custom component.
                    # Keep immutable host name/id and binding separate from display text.
                    label=human_label(slot,key)
                    comp=copy.deepcopy(dict(defs)[kind])
                    def rename(node):
                        if isinstance(node,g.Obj):
                            d=dict(node)
                            if d.get("type")=="Name" and "textStyle" in d:
                                node[:]=g.label_data("Text",style["muted"],19.0,"left",label)
                                return
                            for _,v in node:rename(v)
                        elif isinstance(node,list):
                            for v in node:rename(v)
                    rename(comp)
                    unique="control_%d"%p.index
                    defs.append((unique,comp))
                    add(p,bounds,unique,slot);seen.add(p.index)
            tabs.append(g.obj(("version",1),("tabName",page),("fnKeyIndex",pi),("fnKeySubIndex",sub),
                ("componentDefinition",g.component_definition([],children,style["background"])),("qlinkBoundsData",[])))
    if seen!=set(p.index for p in params[1:]) or len(tabs)>32:raise ValueError("UI coverage/tab limit failure")
    replacements=[g.obj(("key",p.handle),("value",list(p.choices))) for p in params if p.is_discrete]
    tui=g.obj(("pageData",g.obj(("version",1),
        ("componentDefinitions",g.obj(("version",2),("importFiles",[]),("localComponentDefinitions",[g.obj(("key",k),("value",v)) for k,v in defs]))),
        ("replacementStrings",replacements),("info",g.obj(("version",1),("type","CompleteDescription"))),("tabs",tabs))))
    qmap=lambda:g.obj(*[("Q-Link %d"%i,-1) for i in range(1,17)])
    entries=[g.obj(("Tab",pi+1),("SubTab",sub+1),("Bank Direction","RowTopDown"),("Q-Links",qmap()))
             for pi,page in enumerate(PAGES) for sub in range(max(1,max((len(by[s][page])+11)//12 for s in by)))]
    qlinks=g.obj(("version",4),("info",g.obj(("version",1),("type","CompleteDescription"))),
        ("Screen Mode Q-Links",g.obj(("version",4),("map",entries))),("Program Mode Q-Links",qmap()))
    (a.out/"TUI.json").write_text(g.dump_json(tui)+"\n")
    (a.out/"Q-Links.json").write_text(g.dump_json(qlinks)+"\n")
    print("ARS MPC skin:",len(seen),"effect-specific parameters,",len(tabs),"tabs")
if __name__=="__main__":main()
