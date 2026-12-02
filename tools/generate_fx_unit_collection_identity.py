#!/usr/bin/env python3
"""Build-local identities from the existing validated private asset index."""
import argparse
import json
import math
import re
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"force_plugin"/"tools"))
from generate_factory_program_batch import parse_index

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--provider-index",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    args=p.parse_args()
    rows=parse_index(args.provider_index)
    if [r["slot"] for r in rows]!=list(range(1,51)):
        raise ValueError("Expected exactly ROM01–50 in slot order")
    manifest=ROOT/"include"/"trollfx"/"fx_unit_collection_slots.inc"
    selected=[]
    for line in manifest.read_text(encoding="utf-8").splitlines():
        line=line.strip()
        if not line or line.startswith("//"):
            continue
        match=re.fullmatch(r'TROLLFX_COLLECTION_SLOT\((\d+),\s*("[^"]*")\)',line)
        if not match:
            raise ValueError(f"Malformed collection manifest: {line}")
        selected.append((int(match[1]),json.loads(match[2])))
    ids=[slot for slot,_ in selected]
    if len(ids)!=50 or ids!=sorted(set(ids)) or any(not 1<=slot<=50 for slot in ids):
        raise ValueError("Expected 50 unique ascending ROM slots")
    identities=[]
    for slot,name in selected:
        r=rows[slot-1]
        if r["name"]!=name:
            raise ValueError(f"ROM{slot:02d}: expected {name!r}, got {r['name']!r}")
        if not math.isfinite(r["rate_hz"]) or not 8000<=r["rate_hz"]<=96000 or not 1<=r["active_words"]<=160:
            raise ValueError(f"ROM{slot:02d}: unsupported identity")
        if r["input_port"]==r["output_port"]:
            raise ValueError(f"ROM{slot:02d}: unsupported route")
        identities.append("    {%d,%s,%s,%d,%d,%.12g,%d,{%d,%d,%d,true}}"%(
            slot,json.dumps(r["name"]),json.dumps(r["program_sha256"]),r["active_words"],r["end_word"],
            r["rate_hz"],r["variation"],r["host_serial"],r["input_port"],r["output_port"]))
    args.output.mkdir(parents=True,exist_ok=True)
    (args.output/"FxUnitCollectionIdentities.hpp").write_text(
        '#pragma once\n#include "FactoryPackageProvider.h"\n#include <array>\n'
        f'inline const std::array<FactoryEffectIdentity,{len(selected)}> kCollectionIdentities{{{{\n'+
        ",\n".join(identities)+'\n}};\n',encoding="utf-8")
if __name__=="__main__":
    main()
