#!/usr/bin/env python3
"""Generate private build-only identity data for the FX Unit switching pilot."""
import argparse
import json
import math
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"force_plugin"/"tools"))
from generate_factory_program_batch import parse_index
SLOTS={1:"HALL REVERB",4:"DUAL DELAYS",28:"GUITAR AMP1",37:"PHASER+DDL"}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--provider-index",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    args=p.parse_args()
    rows={r["slot"]:r for r in parse_index(args.provider_index)}
    identities=[]
    for slot,name in SLOTS.items():
        r=rows[slot]
        if r["name"]!=name or not math.isfinite(r["rate_hz"]) or not 8000<=r["rate_hz"]<=96000 or not 1<=r["active_words"]<=160:
            raise ValueError(f"ROM{slot:02d}: unexpected identity")
        if r["end_word"]+1!=r["active_words"] or r["input_port"]==r["output_port"]:
            raise ValueError(f"ROM{slot:02d}: invalid geometry or route")
        identities.append("    {%d,%s,%s,%d,%d,%.12g,%d,{%d,%d,%d,true}}"%(
            slot,json.dumps(name),json.dumps(r["program_sha256"]),r["active_words"],r["end_word"],
            r["rate_hz"],r["variation"],r["host_serial"],r["input_port"],r["output_port"]))
    args.output.mkdir(parents=True,exist_ok=True)
    (args.output/"FxUnitPilotIdentities.hpp").write_text(
        '#pragma once\n#include "FactoryPackageProvider.h"\n#include <array>\n'
        'inline const std::array<FactoryEffectIdentity,4> kPilotIdentities{{\n'+
        ",\n".join(identities)+'\n}};\n',encoding="utf-8")
if __name__=="__main__":
    main()
