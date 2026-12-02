#!/usr/bin/env python3
"""Validate target factory packages, then replay identical frames/writes through
FactoryRuntime, direct ES5510, and the isolated MAME-derived DSP model.
All package paths and importer audits stay in a private output directory.
"""
from __future__ import annotations
import argparse, csv, hashlib, json, subprocess, sys
from collections import Counter
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
IMPORTER=ROOT/"tools/audio_validation/import_factory_effect_collection.py"
CPP=ROOT/"tools/audio_validation/ar_dsp_lab_matched_renderer.cpp"
EXPECTED={
 7:{"name":"PHASER+REVRB","checkpoint":"f17883321877f522dc8105fbff3b825a45769870144c82a46b9d876f7f04abf0","program":"b77666aa1aeca2357b4a66416286d84817a2786f2fa83db164d185a16d0cd120","schedule":"e4ddcada28ebb597f2d598d2ce5b5d2eefd2ba44cd2049a9444a27ec89343b13","events":205},
 8:{"name":"FLANGER+REV","checkpoint":"755a6a204a12d6e5f666235193eb1ddd17f4d67acd363aad959de9e10f63326a","program":"6b670218377c1fb52e0c01d33534fda5426aaa87558c9ba491c416b4c19d3fc4","schedule":"dd9d856d8aacda96bc9fcb33410eba1b517200a410ff1191c6e4b1bb0c982d61","events":223},
 37:{"name":"PHASER+DDL","checkpoint":"9fac50afc5d3450e2d3fa3c282753c53cb70746b02ae510f7a1af8ea31996ea0","program":"228e89811afaff1c864975bda65d7af0dac5c414d98abcbbf6abee24b07a98a6","schedule":"24c1792f4403ef43bd13c17986da9adb793865538ecfce421b0d53bde0526d82","events":125}}
def sha(path):
 h=hashlib.sha256()
 with path.open("rb") as f:
  for block in iter(lambda:f.read(1<<20),b""):h.update(block)
 return h.hexdigest()
def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument("--packages",type=Path,required=True);ap.add_argument("--output",type=Path,required=True);ap.add_argument("--frames",type=int,default=32768,help="fixed to the complete 32768-frame captured schedule window");a=ap.parse_args()
 packages=a.packages.resolve(strict=True);out=a.output.resolve();repo=ROOT.resolve()
 if out==repo or repo in out.parents:raise ValueError("output directory must be outside the Git checkout")
 if a.frames!=32768:raise ValueError("frames must equal 32768 to replay the complete captured firmware schedule")
 out.mkdir(parents=True,exist_ok=True);audit_path=out/"private-collection-import-audit.json"
 subprocess.run([sys.executable,str(IMPORTER),str(packages),"--output",str(audit_path)],check=True,cwd=ROOT)
 audit=json.loads(audit_path.read_text());indexed={int(x["slot"]):x for x in audit.get("slots",[])};binary=out/"ar-dsp-lab-matched-renderer"
 trace_dir=out/"raw-traces";trace_dir.mkdir(exist_ok=True)
 subprocess.run(["c++","-std=c++17","-O2","-Wall","-Wextra","-Wpedantic","-DTROLLFX_ENABLE_ES5510_DIAGNOSTICS=1",
  "-I"+str(ROOT/"include"),"-I"+str(ROOT/"src"),"-I"+str(ROOT/"third_party/trollfx_mame_es5510"),str(CPP),
  str(ROOT/"src/factory_runtime_audio_adapter.cpp"),str(ROOT/"src/es5510_factory_runtime.cpp"),str(ROOT/"src/es5510.cpp"),str(ROOT/"third_party/trollfx_mame_es5510/mame_es5510_standalone.cpp"),"-o",str(binary)],check=True,cwd=ROOT)
 results=[]
 for slot,expected in EXPECTED.items():
  item=indexed.get(slot)
  if not item or item.get("registry_eligible") is not True or not item.get("descriptor"):raise ValueError(f"slot {slot} rejected by private package importer")
  d=item["descriptor"]
  if d["factory_name"]!=expected["name"] or d["program_sha256"]!=expected["program"]:raise ValueError(f"slot {slot} program identity differs from pinned evidence")
  checkpoint=Path(d["run_checkpoint_path"]).resolve(strict=True);schedule=Path(d["firmware_event_schedule_path"]).resolve(strict=True)
  if sha(checkpoint)!=expected["checkpoint"] or sha(schedule)!=expected["schedule"]:raise ValueError(f"slot {slot} checkpoint/schedule hash differs from pinned evidence")
  if len(d["firmware_event_schedule"])!=expected["events"]:raise ValueError(f"slot {slot} scheduled-write count changed")
  if abs(float(d["factory_reference_rate_hz"])-29761.895)>1e-9:raise ValueError(f"slot {slot} factory rate changed")
  if d["routing"]!={"host_serial_mode":72,"input_port":2,"output_port":1,"stereo":True}:raise ValueError(f"slot {slot} route changed")
  cmd=[str(binary),str(slot),d["factory_name"],str(d["active_program_words"]),d["program_sha256"],str(checkpoint),sha(checkpoint),str(d["factory_reference_rate_hz"]),str(schedule),str(a.frames),str(trace_dir/f"slot-{slot:02d}" )]
  run=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True)
  if run.returncode:raise RuntimeError(f"slot {slot} replay failed ({run.returncode}): {run.stderr.strip()} {run.stdout.strip()}")
  result=json.loads(run.stdout)
  if any(result[k]!=expected["events"] for k in ("ordered_firmware_events","direct_events_applied","mame_events_applied","runtime_events_applied")):raise ValueError(f"slot {slot} did not consume every captured CPU write")
  direct_trace=trace_dir/f"slot-{slot:02d}.direct.csv";mame_trace=trace_dir/f"slot-{slot:02d}.mame.csv"
  if direct_trace.exists() and mame_trace.exists():
   def read_trace(path):
    with path.open(newline="") as f:return [row for row in csv.reader(f) if row]
   left,right=read_trace(direct_trace),read_trace(mame_trace)
   instructions=lambda rows:[(int(r[2],16),r[3]) for r in rows if r[0]=="I"]
   result["instruction_words_identical_at_first_divergence_frame"]=instructions(left)==instructions(right)
   left_rq=[r for r in left if r[0]=="RQ"];right_rq=[r for r in right if r[0]=="RQ"]
   first_address=None
   for x,y in zip(left_rq,right_rq):
    if int(x[5],16)!=int(y[5],16):
     first_address={"frame":int(x[1]),"pc":int(x[2],16),"direct_address":f"0x{int(x[5],16):08x}","mame_address":f"0x{int(y[5],16):08x}","direct_access":int(x[4]),"mame_access":int(y[4])};break
   result["first_ram_request_address_difference"]=first_address
   result["divergence_trace_sha256"]={"direct":sha(direct_trace),"mame":sha(mame_trace)}
  if result["direct_vs_mame_register_diff_pairs"] and "first_ram_request_address_difference" not in result:
   raise ValueError(f"slot {slot} diverged without producing a private instruction trace")
  frames_by_event=[int(e["relative_dsp_frame"]) for e in d["firmware_event_schedule"]]
  frame_counts=Counter(frames_by_event)
  result.update(checkpoint_sha256=expected["checkpoint"],program_sha256=expected["program"],schedule_sha256=expected["schedule"],schedule_window_frames=32768,
   cpu_schedule_first_event_frame=min(frames_by_event),cpu_schedule_last_event_frame=max(frames_by_event),
   cpu_schedule_distinct_event_frames=len(frame_counts),cpu_schedule_multiwrite_frames=sum(v>1 for v in frame_counts.values()),
   mame_register_and_serial_parity=result["direct_vs_mame_register_diff_pairs"]==0 and result["direct_vs_mame_serial_diff_samples"]==0,
   runtime_adapter_bit_exact_after_latency_alignment=result["runtime_vs_direct_nonzero_float_differences"]==0,
   registry_audio_host_adapter_bit_exact=result["registry_host_adapter_nonzero_differences"]==0,
   host_rate_direct_runtime_schedule_complete=result["host_rate_direct_runtime_scheduled_writes_applied"]==expected["events"])
  first=result.get("first_direct_vs_mame_divergence")
  if first:result["first_direct_vs_mame_divergence_hex"]={"frame":first["frame"],"register":f"0x{first['register']:02X}","direct":f"0x{first['direct']:06X}","mame":f"0x{first['mame']:06X}"}
  results.append(result)
 report={"schema":"ar-dsp-lab-matched-factory-replay-v1","source_evidence_commit":"ca85a2bb8c7a89874f1e26576e5d321ac49b6ee7","frame_window":a.frames,
  "frames_are_relative_to_first_RUN_instruction":True,"sample_rate_hz":29761.895,"host_serial_mode":"0x48","input_port":2,"output_port":1,
  "stimulus":"fixed deterministic asymmetric PCM16 multitone at 431/997 Hz plus frame-zero marker",
  "model_roles":{"direct":"ES5510 core loaded from original OS RUN-boundary capture","reference":"isolated MAME-derived ES5510 model loaded from same capture","production":"FactoryRuntime generic validated package loader and scheduled-write queue"},
  "cpu_events":"ordered post-RUN firmware GPR schedule captured by original OS; identical frame/index/value sequence replayed by direct, MAME, and FactoryRuntime paths",
  "results":results,"limits":["Schedule evidence covers only the first 32768 DSP frames after RUN; later CPU behavior is not represented.","Direct ES5510 and FactoryRuntime use the same repository DSP core; their exact match validates loading, scheduling, routing and latency alignment, not independent arithmetic.","MAME-derived parity is a second DSP implementation, not a physical hardware measurement or full MC68302 CPU boot."]}
 path=out/"ar-dsp-lab-matched-replay.json";path.write_text(json.dumps(report,indent=2)+"\n")
 print(json.dumps({"report":str(path),"results":results},indent=2));return 0
if __name__=="__main__":
 try:raise SystemExit(main())
 except (OSError,ValueError,KeyError,TypeError,subprocess.CalledProcessError,RuntimeError,json.JSONDecodeError) as e:
  print(f"run_ar_dsp_lab_matched_replay: {e}",file=sys.stderr);raise SystemExit(2)
