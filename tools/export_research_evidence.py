#!/usr/bin/env python3
"""Build sanitized per-effect research indexes without copying machine captures.

The tool packages the documented parameter catalog and indexes supplied
research roots by effect tokens. It never copies a source file into an export;
newly discovered facts must be reviewed and summarized by an engineer.
"""
from __future__ import annotations
import argparse, json, re
from pathlib import Path

REPORTS = ('dsp-register-usage.json','initialization-summary.json','routing.json')

def load(path):
    with path.open(encoding='utf-8') as f: return json.load(f)

def write(path,obj):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(obj,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')

def safe_id(text): return re.sub(r'[^a-z0-9]+','-',text.lower()).strip('-')

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--catalog',type=Path,required=True,help='ASR10_FACTORY_PARAMETER_CATALOG_V1.json')
    ap.add_argument('--output',type=Path,required=True,help='evidence output directory')
    ap.add_argument('--source-root',type=Path,action='append',default=[],help='Existing repo/worktree to index; may be repeated')
    ap.add_argument('--slot',type=int,action='append',help='Limit output to slot(s), default all catalog effects')
    args=ap.parse_args()
    catalog=load(args.catalog)
    effects=catalog.get('effects',[])
    if args.slot: effects=[e for e in effects if e.get('slot') in args.slot]
    roots=[p.resolve() for p in args.source_root]
    files=[]
    for root in roots:
        if root.exists():
            for p in root.rglob('*'):
                parts={part.lower() for part in p.parts}
                if not p.is_file() or parts & {'.git','private-results','firmware','roms','captures','build','dist'}: continue
                if p.suffix.lower() in ('.md','.json','.csv','.hpp','.h','.cpp','.py'):
                    files.append((root,p))
    for effect in effects:
        slot=int(effect['slot']); eid=str(effect.get('id',f'ROM-{slot:02d}')); name=effect.get('factory_name','Unknown')
        folder=args.output/f'rom{slot:02d}'
        params=[]
        for p in effect.get('parameters',[]):
            params.append({'id':p.get('id'),'display_name':p.get('display_name'),'displayed_range':p.get('documented_range'),'displayed_default':p.get('default'),'internal_raw_range':None,'display_to_raw':None,'handler':None,'selector':None,'ordered_register_destinations':[],'status':'catalog-only; mapping must be researched','source_evidence':p.get('evidence')})
        if not (folder/'parameter-inventory.json').exists():
            write(folder/'parameter-inventory.json',{'schema':'asr10-effect-parameter-inventory-v1','effect':{'slot':slot,'program':eid,'name':name},'catalog_basis':'manual-derived catalog; not exhaustive independently verified specification','parameters':params})
        tokens={eid.lower(),f'rom-{slot:02d}'.lower(),f'rom{slot:02d}'.lower(),safe_id(name)}
        matched=[]
        seen=set()
        for root,path in files:
            try: rel=path.relative_to(root).as_posix()
            except ValueError: continue
            low=rel.lower()
            if any(t and t in low for t in tokens):
                canonical=path.resolve()
                if canonical in seen: continue
                seen.add(canonical)
                matched.append({'source_root_label':root.name,'source_path':rel,'match_basis':'effect token in source path','payload_exported':False})
        idx={'schema':'asr10-evidence-source-index-v1','effect':{'slot':slot,'program':eid,'name':name},'indexed_sources':matched,'private_payload_policy':'source files are indexed only and are not copied; inspect and summarize safe findings manually','research_status':'inventory indexed; mapping evidence has not yet been curated by this exporter'}
        # Preserve curated source provenance on repeat runs. A fresh discovery
        # index is written only to a new directory, not over existing evidence.
        if not (folder/'source-index.json').exists():
            write(folder/'source-index.json',idx)
        for report in REPORTS:
            if not (folder/report).exists():
                write(folder/report,{'schema':'asr10-research-report-placeholder-v1','effect':{'slot':slot,'program':eid,'name':name},'status':'unresolved until reviewed evidence is curated','scope':report.removesuffix('.json'),'confirmed_findings':[],'provisional_mappings':[],'unresolved_questions':['No finding is inferred by the exporter. See source-index.json and inspect existing evidence before any new capture.']})
        readme=folder/'README.md'
        if not readme.exists():
            readme.write_text(f'# {eid} {name} evidence index\n\nGenerated from the manual-derived catalog and local source-path index. Review existing evidence before running new experiments. `parameter-inventory.json` is not a recovered mapping. JSON report files explicitly distinguish missing curated findings from facts. Private captures, ROMs, firmware, credentials and full memory dumps are never copied by this tool.\n',encoding='utf-8')
    print(f'Indexed {len(effects)} effects into {args.output}')
if __name__=='__main__': main()
