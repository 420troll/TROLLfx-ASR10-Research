#!/usr/bin/env python3
"""Run native, all-slot ARS MPC VST2 verification against private local assets."""
from __future__ import annotations
import argparse, hashlib, json, math, os, random, shutil, struct, subprocess, sys, tempfile
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]

def sha(path:Path)->str:
    h=hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda:f.read(1<<20),b""):h.update(block)
    return h.hexdigest()

def run(args,*,env=None):
    p=subprocess.run([str(x) for x in args],text=True,capture_output=True,env=env)
    if p.returncode:raise RuntimeError(f"command failed ({p.returncode}): {' '.join(map(str,args))}\n{p.stdout}\n{p.stderr}")
    return p.stdout

def stimulus(path:Path,frames=8192):
    rng=random.Random(0x5510A551)
    with path.open("wb") as f:
        for i in range(frames):
            nl,nr=rng.uniform(-0.015,0.015),rng.uniform(-0.015,0.015)
            left=0.18*math.sin(2*math.pi*330*i/48000)+nl
            right=0.17*math.sin(2*math.pi*277*i/48000+0.31)+nr
            f.write(struct.pack("<ff",left,right))

def prepare_assets(collection:Path,work:Path)->tuple[Path,dict]:
    index=collection/"provider-index.tsv"
    if index.is_file():
        lines=index.read_text().splitlines()
        if lines and lines[0]=="TROLLFX_FORCE_ASSETS\t1":
            slots=[]
            for line in lines[1:]:
                fields=line.split("\t")
                if len(fields)!=15:raise RuntimeError("prevalidated runtime asset index has a malformed row")
                slots.append(int(fields[0]))
            if sorted(slots)!=list(range(1,51)):raise RuntimeError("prevalidated runtime asset index is not complete for slots 1–50")
            return collection,{"eligible_slots":len(slots),"source":"prevalidated runtime asset tree"}
    assets=work/"FactoryAssets"
    result=json.loads(run([sys.executable,ROOT/"force_plugin/tools/prepare_force_assets.py",collection,assets]))
    return assets,result

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for name in ("native-plugin","arm32-plugin","sdk","collection","params","report"):
        ap.add_argument("--"+name,required=True,type=Path)
    ap.add_argument("--cxx",default=os.environ.get("CXX","g++"))
    a=ap.parse_args();native=a.native_plugin.resolve(strict=True);arm=a.arm32_plugin.resolve(strict=True)
    sdk=a.sdk.resolve(strict=True);collection=a.collection.resolve(strict=True);params_path=a.params.resolve(strict=True)
    params=json.loads(params_path.read_text())["params"]
    if params[0].get("name")!="Effect" or len(params[0].get("choices",[]))!=50:raise RuntimeError("SDK dump does not contain the 50-choice selector")
    mappings=[p for p in params[1:] if p["name"].split("_",1)[-1].removesuffix("~")!="variation" and
              not p["name"].split("_",1)[-1].removesuffix("~").startswith("send")]
    if len(params)!=874 or len(mappings)!=682:raise RuntimeError(f"expected 874 host parameters / 682 effect mappings, got {len(params)} / {len(mappings)}")
    a.report=a.report.resolve();a.report.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="trollfx-ars-mpc-test-") as td:
        work=Path(td);assets=work/"FactoryAssets";renders=work/"renders";renders.mkdir();wave=work/"input.f32"
        assets,prepared=prepare_assets(collection,work)
        stimulus(wave)
        expected=work/"params.tsv"
        expected.write_text("".join(f"{p['index']}\t{p['name']}\t{p['default']}\n" for p in params))
        harness=work/"ars-mpc-vst2-test"
        run([a.cxx,"-std=c++17","-O2","-Wall","-Wextra","-Wpedantic","-rdynamic","-I",sdk/"framework",
             ROOT/"tests/ars_mpc_vst2_integration.cpp","-ldl","-pthread","-o",harness])
        env=os.environ.copy();env["TROLLFX_FACTORY_PACKAGES_DIR"]=str(assets)
        native_result=run([harness,native,expected,wave,renders],env=env)
        (work/"native-integration.log").write_text(native_result)
        slot_lines=[line for line in native_result.splitlines() if line.startswith("SLOT ")]
        summary=next((line for line in native_result.splitlines() if line.startswith("ARS_MPC_NATIVE_PASS ")),None)
        if len(slot_lines)!=50 or not summary:raise RuntimeError("native VST did not verify all 50 effect slots")
        fields={}
        for token in summary.split()[1:]:
            k,v=token.split("=",1);fields[k]=v
        if int(fields["parameters"])!=874 or int(fields["mapped_controls"])!=682 or int(fields["callback_allocations"])!=0:
            raise RuntimeError("native parameter count or callback allocation verification failed")
        slots=[];output_hash=hashlib.sha256();non_silent=0
        for line in slot_lines:
            parts=line.split();slot=int(parts[1]);values={}
            for token in parts[3:]:
                key,value=token.split("=",1);values[key]=float(value) if key in ("rms_l","rms_r","peak") else int(value)
            raw=(renders/f"slot-{slot:02}.f32").read_bytes()
            for left,right in struct.iter_unpack("<ff",raw):
                if not math.isfinite(left) or not math.isfinite(right):raise RuntimeError(f"non-finite output at slot {slot}")
                if left!=0.0 or right!=0.0:non_silent+=1
            if values["rms_l"]<=0 or values["rms_r"]<=0:raise RuntimeError(f"silent output at slot {slot}")
            output_hash.update(bytes((slot,)));output_hash.update(raw)
            slots.append({"slot":slot,"status":"PASS","frames":8192,"rms_left":values["rms_l"],
                          "rms_right":values["rms_r"],"peak":values["peak"]})
        host_candidates=[sdk/".sdk-tools/host_sim",sdk/"tools/host_sim"]
        hostsim=next((p for p in host_candidates if p.is_file()),None)
        if hostsim is None:raise RuntimeError("SDK host_sim executable is unavailable")
        wav=work/"sdk-host-sim.wav"
        host_result=subprocess.run([str(hostsim),str(native),"test","--seconds","1","--sr","48000","--block","256","--seed","5510","--wav",str(wav)],
                                   text=True,capture_output=True,env=env)
        (work/"sdk-host-sim.log").write_text(host_result.stdout+"\n"+host_result.stderr)
        if host_result.returncode or "FAIL" in host_result.stdout or not wav.is_file():
            raise RuntimeError("SDK host simulator rejected native ARS MPC binary:\n"+host_result.stdout+"\n"+host_result.stderr)
        report={"schema":"trollfx-force-dsp-integration-report-v1","status":"PASS",
          "engine_id":"native-es5510-factory-runtime-v0.1","mock_backend":False,"binary_bound_native_vst":True,
          "native_binary_sha256":sha(native),"arm32_binary_sha256":sha(arm),
          "test_command":"force_plugin/tools/test_ars_mpc_force.py",
          "input_sha256":sha(wave),"output_sha256":output_hash.hexdigest(),
          "asset_index_sha256":sha(assets/"provider-index.tsv"),"asset_collection_slots":prepared["eligible_slots"],
          "plugin_parameter_count":874,"effect_parameter_mapping_count":682,"verified_slots":list(range(1,51)),
          "processed_dsp_frames":int(fields["processed_dsp_frames"]),"non_silent_output_frames":non_silent,
          "callback_allocations":int(fields["callback_allocations"]),
          "passed_tests":["factory_processing","effect_switching","no_mock_fallback","initialization_validation","stereo_routing",
            "parameter_registration_682_mappings","parameter_endpoint_roundtrip","effect_specific_state_roundtrip",
            "independent_native_dual_delay_bus_mixing","sdk_host_simulator"],
          "slot_results":slots,"switching":{"result":"PASS","minimum_consecutive_slot_rms_delta":float(fields["minimum_switch_delta"])},
          "sdk_host_simulator":{"result":"PASS","wav_sha256":sha(wav)},
          "hardware_execution":"NOT_RUN"}
    a.report.write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps({"result":"PASS","slots":50,"parameters":874,"effect_mappings":682,
      "callback_allocations":0,"arm32_sha256":report["arm32_binary_sha256"],"native_sha256":report["native_binary_sha256"],
      "report":str(a.report)},indent=2))

if __name__=="__main__":
    try:main()
    except (OSError,RuntimeError,ValueError,KeyError,TypeError,json.JSONDecodeError) as exc:
        print(f"test_ars_mpc_force: ERROR: {exc}",file=sys.stderr);raise SystemExit(2)
