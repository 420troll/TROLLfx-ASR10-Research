#!/usr/bin/env python3
"""Build isolated ARS MPC ARM32/ARM64 candidate; never installs."""
import argparse
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from build_release import (ROOT, discover_sdk, discover_toolchain, digest,
                           readelf_info, create_checksums, git_value)
from generate_factory_program_batch import parse_index

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--sdk")
    ap.add_argument("--index", required=True, type=Path)
    ap.add_argument("--out", required=True, type=Path)
    ap.add_argument("--toolchain",default="auto",choices=["auto","zig","gcc"])
    args=ap.parse_args()
    sdk=discover_sdk(args.sdk)
    tc=discover_toolchain(sdk,args.toolchain)
    rows=parse_index(args.index)
    out=args.out.resolve()
    if out.exists(): raise SystemExit("Choose a new output directory")
    with tempfile.TemporaryDirectory(prefix="ars-mpc-") as tmp:
        stage=Path(tmp)/"ARSMPC"
        src=stage/"src";src.mkdir(parents=True)
        for name in ("ARSMPCPlugin.cpp","FactoryPackageProvider.cpp","FactoryPackageProvider.h"):
            shutil.copy2(ROOT/"force_plugin/src"/name,src/name)
        for name in ("es5510.cpp","es5510.h","es5510_capture.h","es5510_factory_runtime.cpp",
                     "factory_program_controller.cpp","rom37_proportional_headroom.hpp"):
            shutil.copy2(ROOT/"src"/name,src/name)
        shutil.copytree(ROOT/"include/trollfx",src/"trollfx")
        ids=[]
        for row in rows:
            q=lambda k:json.dumps(row[k],ensure_ascii=True)
            ids.append("{"+",".join(q(k) for k in ("slot","name","program_sha256","active_words",
                "end_word","rate_hz","variation"))+",{"+",".join(q(k) for k in
                ("host_serial","input_port","output_port"))+",true}}")
        (src/"ARSMPCIdentities.hpp").write_text('#pragma once\n#include "FactoryPackageProvider.h"\n'
            '#include <array>\ninline const std::array<FactoryEffectIdentity,50> kARSMPCIdentities{{\n'
            +",\n".join(ids)+"\n}};\n")
        plugin={"name":"ARS MPC V1.0","manufacturer":"TROLLfx","version":"1.0.0",
                "format":"vst2","kind":"effect","uid":"ARM1","numInputs":2,"numOutputs":2,
                "category":"Effect","file32":"VST/ars-mpc-arm32.so","file64":"VST/ars-mpc-arm64.so",
                "description":"50-effect Retro ASR hardware listening candidate","license":"GPL-3.0-only",
                "releaseChannel":"experimental"}
        (stage/"plugin.json").write_text(json.dumps(plugin,indent=2))
        # Build native dump and both ARM binaries before generating the conditional skin.
        cmd=[sys.executable,str(sdk/"tools/build.py"),str(stage),"--target","all","--no-ui",
             "--toolchain","gcc" if tc["kind"]=="gcc" else "zig",
             "--define","TROLLFX_ENABLE_ES5510_DIAGNOSTICS=0",
             "--define","TROLLFX_ENABLE_HALL_DECAY_COMPAT=1"]
        if tc["kind"] in ("zig","zig-python"):cmd+=["--zig",tc["arg"]]
        subprocess.run(cmd,cwd=sdk,env=tc["env"],check=True)
        pkg=stage/"build"/"TROLLfx - VST - ARS MPC V1.0"
        params=stage/"build"/"params.json"
        if not params.is_file() or not pkg.is_dir():raise RuntimeError("SDK build/dump output missing")
        skins=pkg/"Plugin Skins";skins.mkdir(exist_ok=True)
        subprocess.run([sys.executable,str(ROOT/"force_plugin/tools/generate_ars_mpc_skin.py"),
                        "--sdk",str(sdk),"--params",str(params),"--out",str(skins)],check=True)
        # SDK must emit its supported UI version, even when --no-ui was used.
        (pkg/"version.xml").write_text('<?xml version="1.0" encoding="utf-8"?>\n'
            '<plugincontent version="1.0"><version>1.0.0.0</version>'
            '<uiversion>0.1.0.0</uiversion></plugincontent>\n')
        (pkg/"factory-assets-path.txt").write_text("/media/SSD250g/TROLLfx/ASR10/factory-effects\n")
        shutil.copy2(ROOT/"LICENSE",pkg/"LICENSE")
        shutil.copytree(ROOT/"force_plugin/LICENSES",pkg/"LICENSES",dirs_exist_ok=True)
        validation=subprocess.run([sys.executable,str(sdk/"tools/validate.py"),str(pkg),"--params",str(params)],
                                  text=True,capture_output=True)
        print(validation.stdout,end="")
        if validation.stderr:print(validation.stderr,file=sys.stderr,end="")
        if validation.returncode:raise RuntimeError("Akai SDK package validation failed")
        reader=shutil.which("readelf")
        if not reader:raise RuntimeError("readelf required")
        abi={a:readelf_info(reader,pkg/plugin[f],a) for a,f in (("arm32","file32"),("arm64","file64"))}
        arm32_hash=digest(pkg/plugin["file32"]);arm64_hash=digest(pkg/plugin["file64"])
        manifest={"name":plugin["name"],"version":plugin["version"],
                  "source_commit":git_value(ROOT,"rev-parse","HEAD"),"sdk_commit":git_value(sdk,"rev-parse","HEAD"),
                  "asset_index_sha256":digest(args.index),"release_state":"candidate","playable":False,
                  "hardware_test":"NOT_RUN","sdk_validation":{"result":"PASS","validator":"Akai SDK tools/validate.py"},
                  "abi":abi,"arm32_sha256":arm32_hash,"arm64_sha256":arm64_hash,
                  "binaries":{"arm32_sha256":arm32_hash,"arm64_sha256":arm64_hash},
                  "plugin_identity":{"name":plugin["name"],"manufacturer":plugin["manufacturer"],"uid":plugin["uid"]}}
        (pkg/"release-manifest.json").write_text(json.dumps(manifest,indent=2))
        create_checksums(pkg)
        shutil.copytree(pkg,out)
        shutil.copy2(params,out.parent/(out.name+".params.json"))
        native=stage/"build/native/ars-mpc-v1-0.so"
        if not native.is_file():raise RuntimeError("SDK native test binary missing")
        shutil.copy2(native,out.parent/(out.name+".native.so"))
        print("Candidate only:",out)
if __name__=="__main__":main()
