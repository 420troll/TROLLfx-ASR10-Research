#!/usr/bin/env python3
"""Discover the Force SDK/toolchain, build all SDK targets and package a gated candidate."""
from __future__ import annotations
import argparse, datetime, hashlib, json, os, platform, re, shutil, subprocess, sys, tempfile, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PLUGIN_FOLDER = "TROLLfx - VST - ASR10 FX Collection"
PACKAGE_ROOT = ROOT / "force_plugin" / "dist"
SDK_BASE_COMMIT = "4521c247a2deae30efb9e93d53fc8f9390c51e81"
SDK_HEADER_BASE_SHA256 = "d77aaf02e97d1e25ca852e4577c22f1a3edbae06d7c597fcb3c69ea296e27492"
SDK_HEADER_PATCHED_SHA256 = "d883affa81635e1e63c67faedf6ff5a248be8c5098849c749fd05e2a22619ac0"

def run(args, *, cwd=None, env=None, check=True):
    p = subprocess.run([str(x) for x in args], cwd=cwd, env=env, text=True,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if check and p.returncode:
        raise RuntimeError(f"command failed ({p.returncode}): {' '.join(map(str,args))}\n{p.stdout}")
    return p

def digest(path: Path) -> str:
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1024*1024),b''): h.update(block)
    return h.hexdigest()

def source_digest() -> str:
    h=hashlib.sha256()
    inputs=("force_plugin/plugin.json","force_plugin/ui.json","force_plugin/src/ASR10FXCollection.cpp",
            "force_plugin/src/ES5510DSPBackend.cpp","force_plugin/src/ES5510DSPBackend.h",
            "force_plugin/src/ES5510FactoryPackageProvider.cpp","force_plugin/src/ES5510FactoryPackageProvider.h","force_plugin/effects.json",
            "src/es5510.cpp","src/es5510.h","src/es5510_capture.h","src/es5510_factory_runtime.cpp",
            "src/hall_decay_native_adapter.cpp","include/trollfx/hall_decay_native_adapter.hpp",
            "include/trollfx/es5510_hall_decay_control.hpp",
            "include/trollfx/es5510_factory_runtime.hpp","include/trollfx/es5510_factory_registry.hpp",
            "include/trollfx/es5510_factory_parameter_control_v01.hpp",
            "include/trollfx/es5510_factory_parameter_discovery_v02.hpp",
            "include/trollfx/es5510_factory_parameter_discovery_v03.hpp",
            "include/trollfx/es5510_factory_editor_v03.hpp",
            "include/trollfx/es5510_factory_editor_v04.hpp",
            "include/trollfx/es5510_hall_v02_maps.hpp",
            "docs/ASR10_FACTORY_EDITOR_REGISTRY_V03.json",
            "docs/ASR10_FACTORY_EDITOR_REGISTRY_V04.json",
            "docs/ASR10_TOUCHSCREEN_FIRST_V1.md",
            "docs/ASR10_FORCE_DYNAMIC_EDITOR_V04.md",
            "docs/ASR10_FORCE_DYNAMIC_EDITOR_V41.md",
            "docs/ASR10_FACTORY_PARAMETER_RECOVERY_V03.json",
            "tests/force_vst_binary_audio_test.cpp",
            "tests/force_vst_wrapper_audio_test.cpp",
            "tests/hall_vst_audio_v03.cpp",
            "docs/HALL_V03_PROVISIONAL_MAPPINGS.md",
            "tests/fixtures/force_vst_dynamic_display_expectations.hpp",
            "tests/parameter_controls/test_editor_v04.py",
            "tests/parameter_controls/test_editor_registry_v03.py",
            "force_plugin/tools/test_catalog.py",
            "force_plugin/tools/layout_hall_v03_skin.py",
            "tools/generate_hall_v02_maps.py",
            "force_plugin/tools/test_packaged_vst.py",
            "force_plugin/tools/test_arm32_vst_qemu.py",
            "force_plugin/tools/test_es5510_backend.sh",
            "force_plugin/tools/prepare_native_test_packages.py",
            "force_plugin/tools/prepare_force_assets.py",
            "force_plugin/tests/test_release_infrastructure.py",
            "force_plugin/tools/build_release.py",
            "force_plugin/patches/mpc_plugin_legacy_state_migration.patch",
            "force_plugin/src/ASR10VST2TestAPI.h",
            "tools/force_simulator/tests/test_native_integration.py",
            "tools/force_simulator/tests/test_skin_layout.py",
            "force_plugin/tests/fixtures/README.md",
            "force_plugin/tests/fixtures/hall_decay_legacy_v2_0.chunk",
            "force_plugin/tests/fixtures/hall_decay_legacy_v2_1.chunk",
            "tools/parameter_controls/build_editor_registry_v03.py",
            "tools/parameter_controls/build_editor_v04.py",
            "tools/force_simulator/compact_skin.py")
    inputs += tuple(str(p.relative_to(ROOT)) for p in sorted((ROOT/"force_plugin/assets").rglob("*")) if p.is_file())
    inputs += ("force_plugin/graphics/v3/asset-manifest.json",)
    for rel in inputs:
        h.update(rel.encode()+b"\0"); h.update((ROOT/rel).read_bytes())
    return h.hexdigest()

def unassign_hardware_qlinks(qlink_data: dict) -> None:
    """Keep the SDK-required map structure while removing all control bindings."""
    link_names=[f"Q-Link {number}" for number in range(1,17)]
    screen=qlink_data.get("Screen Mode Q-Links")
    if not isinstance(screen,dict) or not isinstance(screen.get("map"),list):
        raise RuntimeError("SDK Q-Links.json lacks Screen Mode map entries")
    for entry in screen["map"]:
        if not isinstance(entry,dict): raise RuntimeError("SDK Screen Mode Q-Link entry is malformed")
        qmap=entry.get("Q-Links")
        if not isinstance(qmap,dict): raise RuntimeError("SDK Screen Mode Q-Link entry lacks Q-Links")
        for name in link_names: qmap[name]=-1
    program=qlink_data.get("Program Mode Q-Links")
    if not isinstance(program,dict): raise RuntimeError("SDK Q-Links.json lacks Program Mode map")
    for name in link_names: program[name]=-1

def locked_hardware_qlink_maps(qlink_data: dict) -> list[list[int]]:
    """Return the exact serialized Screen Mode Q-Link assignments for provenance."""
    screen=qlink_data.get("Screen Mode Q-Links", {})
    maps=screen.get("map", [])
    link_names=[f"Q-Link {number}" for number in range(1,17)]
    if not maps:
        raise RuntimeError("SDK Q-Links.json lacks Screen Mode map entries")
    result=[]
    for entry in maps:
        qmap=entry.get("Q-Links") if isinstance(entry,dict) else None
        if not isinstance(qmap,dict) or any(qmap.get(name) != -1 for name in link_names):
            raise RuntimeError("touchscreen-first package requires every Screen Mode Q-Link unassigned")
        result.append([int(qmap[name]) for name in link_names])
    return result

def make_patched_sdk_overlay(base_sdk: Path) -> tuple[Path, str]:
    """Copy the pinned SDK to an isolated temp tree and apply the repository patch."""
    commit=git_value(base_sdk,"rev-parse","HEAD")
    if commit!=SDK_BASE_COMMIT:
        raise RuntimeError(f"SDK base commit must be {SDK_BASE_COMMIT}, got {commit}")
    source_header=base_sdk/"framework"/"mpc_plugin.h"
    if digest(source_header)!=SDK_HEADER_BASE_SHA256:
        raise RuntimeError("SDK framework header does not match the pinned unmodified base digest")
    patch_file=ROOT/"force_plugin/patches/mpc_plugin_legacy_state_migration.patch"
    overlay=Path(tempfile.mkdtemp(prefix="trollfx-asr10-sdk-overlay-"))
    shutil.copytree(base_sdk,overlay,dirs_exist_ok=True,ignore=shutil.ignore_patterns(".git"))
    applied=run(["patch","-p1","-i",patch_file],cwd=overlay,check=False)
    if applied.returncode:
        shutil.rmtree(overlay,ignore_errors=True)
        raise RuntimeError("could not apply repository SDK migration patch to isolated overlay:\n"+applied.stdout)
    patched_header=overlay/"framework"/"mpc_plugin.h"
    if digest(patched_header)!=SDK_HEADER_PATCHED_SHA256:
        shutil.rmtree(overlay,ignore_errors=True)
        raise RuntimeError("patched SDK header digest does not match the reviewed migration overlay")
    return overlay,commit

def immutable_candidate_path(dist_root: Path, version: str, source_hash: str, stamp: str|None=None) -> Path:
    stamp=stamp or datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    path=dist_root/"candidates"/f"{version}-candidate-{source_hash[:12]}-{stamp}"
    if path.exists(): raise FileExistsError(f"refusing to overwrite existing candidate: {path}")
    return path

def git_value(repo: Path, *args: str, default="unknown") -> str:
    p=run(["git","-C",repo,*args],check=False)
    return p.stdout.strip() if p.returncode == 0 else default

def valid_sdk(path: Path) -> bool:
    return all((path/x).is_file() for x in ("tools/build.py","tools/validate.py","framework/mpc_plugin.h"))

def discover_sdk(override: str|None) -> Path:
    candidates=[]
    for value in (override,os.environ.get("AKAI_FORCE_SDK"),os.environ.get("MPC_PLUGIN_SDK")):
        if value: candidates.append(Path(value).expanduser())
    candidates += [ROOT.parent/"AkaiForceSDK", Path.home()/"research/AkaiForceSDK",
                   Path.home()/"work/AkaiForceSDK", Path("/opt/akai-force-sdk")]
    seen=set()
    for candidate in candidates:
        try: p=candidate.resolve(strict=True)
        except OSError: continue
        if p not in seen and valid_sdk(p): return p
        seen.add(p)
    tried="\n".join(f"  - {x}" for x in candidates)
    raise RuntimeError("Could not locate a compatible Akai/InMusic SDK. Set AKAI_FORCE_SDK or --sdk. Tried:\n"+tried)

def zig_candidates(sdk: Path):
    py_candidates=[]
    if os.environ.get("ZIG_PYTHON"): py_candidates.append(Path(os.environ["ZIG_PYTHON"]).expanduser())
    py_candidates.append(Path(sys.executable))
    for p in (Path("/tmp/trollfx-force-zig"), Path("/tmp/trollfx-zig"), sdk/".sdk-tools/zigenv/lib"):
        if p.exists():
            if (p/"ziglang/__main__.py").is_file():
                # Build.py accepts a python executable and imports ziglang from inherited PYTHONPATH.
                py_candidates.append(Path(sys.executable))
    for py in py_candidates:
        extras=[]
        for p in (Path(os.environ.get("ZIG_PYTHONPATH","/tmp/trollfx-force-zig")),Path("/tmp/trollfx-zig")):
            if (p/"ziglang/__main__.py").is_file(): extras.append(str(p))
        env=os.environ.copy()
        if extras: env["PYTHONPATH"]=os.pathsep.join(extras+[env.get("PYTHONPATH","")]).rstrip(os.pathsep)
        check=run([py,"-m","ziglang","version"],env=env,check=False)
        if check.returncode==0 and check.stdout.strip():
            return {"kind":"zig-python","arg":str(py),"version":check.stdout.strip(),"env":env,
                    "command":f"{py} -m ziglang"}
    z=os.environ.get("ZIG") or shutil.which("zig")
    if z:
        q=run([z,"version"],check=False)
        if q.returncode==0: return {"kind":"zig","arg":z,"version":q.stdout.strip(),"env":os.environ.copy(),"command":z}
    return None

def discover_toolchain(sdk: Path, requested: str):
    if requested in ("auto","zig"):
        z=zig_candidates(sdk)
        if z: return z
        if requested=="zig": raise RuntimeError("Zig was requested but no working zig binary or ziglang Python module was found. Set ZIG, ZIG_PYTHON, or ZIG_PYTHONPATH.")
    if requested in ("auto","gcc"):
        arm=shutil.which("arm-linux-gnueabihf-g++")
        a64=shutil.which("aarch64-linux-gnu-g++")
        if arm and a64:
            vers=run([arm,"--version"],check=False).stdout.splitlines()[0]
            return {"kind":"gcc","arg":None,"version":vers,"env":os.environ.copy(),"command":"arm-linux-gnueabihf-g++ + aarch64-linux-gnu-g++","paths":{"arm32":arm,"arm64":a64}}
    raise RuntimeError("No complete cross toolchain found. Install Zig/ziglang (recommended) or both arm-linux-gnueabihf-g++ and aarch64-linux-gnu-g++.")

def readelf_info(readelf: str, binary: Path, expected: str):
    h=run([readelf,"-h",binary]).stdout
    if expected=="arm32":
        if not re.search(r"Class:\s+ELF32",h) or not re.search(r"Machine:\s+ARM\b",h):
            raise RuntimeError(f"wrong ARM32 ELF architecture: {binary}")
        attrs=run([readelf,"-A",binary]).stdout
        if "Tag_ABI_VFP_args: VFP registers" not in attrs or "Tag_CPU_arch: v7" not in attrs:
            raise RuntimeError(f"ARM32 binary is not ARMv7 hard-float: {binary}")
        abi={"elf_class":"ELF32","machine":"ARM","cpu_abi":"ARMv7-A / hard-float (VFP registers)"}
    else:
        if not re.search(r"Class:\s+ELF64",h) or not re.search(r"Machine:\s+AArch64\b",h):
            raise RuntimeError(f"wrong AArch64 ELF architecture: {binary}")
        abi={"elf_class":"ELF64","machine":"AArch64"}
    dynamic=run([readelf,"-d",binary]).stdout
    abi["needed_libraries"]=sorted(set(re.findall(r"Shared library: \[([^]]+)\]",dynamic)))
    versions=run([readelf,"--version-info",binary]).stdout
    glibc=re.findall(r"GLIBC_(\d+)\.(\d+)",versions)
    abi["max_glibc"]=".".join(max(glibc,key=lambda v:(int(v[0]),int(v[1])))) if glibc else "none"
    return abi

def create_checksums(folder: Path):
    sums=[]
    for p in sorted(folder.rglob('*')):
        if p.is_symlink(): raise RuntimeError(f"package may not contain symlinks: {p}")
        if p.is_file() and p.name!="SHA256SUMS": sums.append(f"{digest(p)}  {p.relative_to(folder).as_posix()}")
    (folder/"SHA256SUMS").write_text("\n".join(sums)+"\n")

def create_zip(folder: Path, zip_path: Path):
    zip_path.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(zip_path,"w",zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for p in sorted(folder.rglob('*')):
            if p.is_file(): z.write(p,(folder.name+"/"+p.relative_to(folder).as_posix()),compress_type=zipfile.ZIP_DEFLATED)
    zip_path.with_suffix(zip_path.suffix+".sha256").write_text(f"{digest(zip_path)}  {zip_path.name}\n")

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sdk",help="SDK checkout (or set AKAI_FORCE_SDK)")
    ap.add_argument("--toolchain",choices=("auto","zig","gcc"),default="auto")
    ap.add_argument("--no-zip",action="store_true",help="build validated folder only")
    a=ap.parse_args()
    manifest_data=json.loads((ROOT/"force_plugin/plugin.json").read_text())
    plugin_folder=f"{manifest_data['manufacturer']} - VST - {manifest_data['name']}"
    base_sdk=discover_sdk(a.sdk); tc=discover_toolchain(base_sdk,a.toolchain)
    sdk,sdk_commit=make_patched_sdk_overlay(base_sdk)
    plugins=sdk/"plugins"
    if not plugins.is_dir(): raise RuntimeError(f"SDK lacks plugins directory: {plugins}")
    stage=Path(tempfile.mkdtemp(prefix=".trollfx-asr10-force-",dir=plugins))
    try:
        (stage/"src").mkdir()
        shutil.copy2(ROOT/"force_plugin/plugin.json",stage/"plugin.json")
        shutil.copy2(ROOT/"force_plugin/ui.json",stage/"ui.json")
        shutil.copytree(ROOT/"force_plugin/assets",stage/"assets")
        staged_sources=("force_plugin/src/ASR10FXCollection.cpp","force_plugin/src/ES5510DSPBackend.cpp",
                        "force_plugin/src/ES5510FactoryPackageProvider.cpp",
                        "src/es5510.cpp","src/es5510_factory_runtime.cpp",
                        "src/hall_decay_native_adapter.cpp")
        for rel in staged_sources: shutil.copy2(ROOT/rel,stage/"src"/Path(rel).name)
        shutil.copy2(ROOT/"force_plugin/src/ES5510DSPBackend.h",stage/"src/ES5510DSPBackend.h")
        shutil.copy2(ROOT/"force_plugin/src/ES5510FactoryPackageProvider.h",stage/"src/ES5510FactoryPackageProvider.h")
        for rel in ("src/es5510.h","src/es5510_capture.h","include/trollfx/es5510_factory_runtime.hpp",
                    "include/trollfx/es5510_factory_registry.hpp",
                    "include/trollfx/es5510_factory_parameter_control_v01.hpp",
                    "include/trollfx/es5510_factory_parameter_discovery_v02.hpp",
                    "include/trollfx/es5510_factory_parameter_discovery_v03.hpp",
                    "include/trollfx/es5510_factory_editor_v03.hpp",
                    "include/trollfx/es5510_factory_editor_v04.hpp",
                    "include/trollfx/es5510_hall_v02_maps.hpp",
                    "include/trollfx/hall_decay_native_adapter.hpp",
                    "include/trollfx/es5510_hall_decay_control.hpp"):
            dest=stage/"src"/Path(rel).name if rel.startswith("src/") else stage/"src"/"trollfx"/Path(rel).name
            dest.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(ROOT/rel,dest)
        # Native audio verification uses the actual SDK plugin wrapper and the
        # existing private RUN packages. It is deliberately not a playable marker.
        test_env=os.environ.copy(); test_env["AKAI_FORCE_SDK"]=str(sdk)
        tests=run([ROOT/"force_plugin/tools/test_es5510_backend.sh"],cwd=ROOT,env=test_env,check=False)
        print(tests.stdout,end="")
        if tests.returncode: raise RuntimeError("validator-gated native backend/VST-wrapper audio tests failed")
        args=[sys.executable,sdk/"tools/build.py",stage,"--target","all","--toolchain",("gcc" if tc["kind"]=="gcc" else "zig")]
        if tc["kind"] in ("zig","zig-python"): args += ["--zig",tc["arg"]]
        built=run(args,cwd=sdk,env=tc["env"])
        print(built.stdout,end="")
        staged_out=stage/"build"/plugin_folder
        if not staged_out.is_dir(): raise RuntimeError(f"SDK builder output not found: {staged_out}")
        staged_skins=staged_out/"Plugin Skins"
        staged_tui=staged_skins/"TUI.json"
        staged_qlinks=staged_skins/"Q-Links.json"
        if not staged_tui.is_file() or not staged_qlinks.is_file():
            raise RuntimeError("SDK did not generate the required V4 TUI.json and Q-Links.json; refusing release packaging")
        # Keep the SDK-generated widget positions and parameter/Q-Link bindings,
        # while fitting long V4.1 value strings into their real label bounds.
        compacted=run([sys.executable,ROOT/"tools/force_simulator/compact_skin.py",staged_tui],cwd=ROOT)
        print("Applied generated-skin text profile: "+compacted.stdout.strip())
        tui_data=json.loads(staged_tui.read_text())
        qlink_data=json.loads(staged_qlinks.read_text())
        tabs=tui_data.get("pageData",{}).get("tabs",[])
        maps=qlink_data.get("Screen Mode Q-Links",{}).get("map",[])
        if manifest_data.get("name") == "TROLLfx ASR-10 HALL Reverb V0.3":
            if len(tabs)!=1 or len(maps)!=1 or [t.get("tabName") for t in tabs] != ["HALL"]:
                raise RuntimeError(f"V0.3 requires one HALL page; got {[t.get('tabName') for t in tabs]}")
            layout=run([sys.executable,ROOT/"force_plugin/tools/layout_hall_v03_skin.py",staged_tui],cwd=ROOT)
            print(layout.stdout,end="")
        elif len(tabs)!=2 or len(maps)!=2 or [t.get("tabName") for t in tabs] != ["MAIN","EFFECT"]:
            raise RuntimeError(f"ASR-10 editor requires static MAIN / EFFECT pages; got {[t.get('tabName') for t in tabs]}")
        generated_maps=[dict(item.get("Q-Links",{})) for item in maps]
        print("SDK-generated touch-cell Q-Link defaults: "+json.dumps(generated_maps,sort_keys=True))
        # The SDK requires Q-Links.json, but its grid generator automatically
        # binds parameter cells to hardware Qs and exposes no touch-only flag.
        # This editor is touchscreen-first: keep the SDK schema file and leave
        # all hardware Q-Links unassigned. Touch widgets still call their exact
        # stable VST parameter indices through the SDK.
        unassign_hardware_qlinks(qlink_data)
        staged_qlinks.write_text(json.dumps(qlink_data,indent=2)+"\n")
        print("Touchscreen-first: all Screen Mode and Program Mode hardware Q-Links unassigned")
        locked_q_link_maps = locked_hardware_qlink_maps(qlink_data)
        catalog_env=os.environ.copy(); catalog_env["TROLLFX_GENERATED_SKIN_DIR"]=str(staged_skins)
        catalog=run([sys.executable,ROOT/"force_plugin/tools/test_catalog.py"],cwd=ROOT,env=catalog_env,check=False)
        print(catalog.stdout,end="")
        if catalog.returncode: raise RuntimeError("generated SDK skin failed the locked editor/catalog checks")
        readelf=shutil.which("arm-linux-gnueabihf-readelf") or shutil.which("readelf")
        if not readelf: raise RuntimeError("readelf is required for explicit architecture/ABI verification")
        # SDK output names are derived from the product name and plugin.json;
        # do not assume the main collection's historical binary names when
        # packaging a separately identified research VST.
        slug=re.sub(r"[^a-z0-9]","-",manifest_data["name"].lower())
        native=stage/"build"/"native"/(slug+(".dll" if os.name=="nt" else ".so"))
        arm32=staged_out/manifest_data["file32"]
        arm64=staged_out/manifest_data["file64"]
        if not native.is_file(): raise RuntimeError("SDK build did not emit the native host-simulator binary")
        if not arm32.is_file() or not arm64.is_file(): raise RuntimeError("SDK build did not emit both ARM package targets")
        integration_report=Path(tempfile.gettempdir())/f"trollfx-force-binary-report-{os.getpid()}.json"
        collection=Path(os.environ.get("TROLLFX_FACTORY_PACKAGE_COLLECTION",
            "/home/gamer/research/private-results/asr10-all-50-effects/validated-packages"))
        host_sim=sdk/".sdk-tools/host_sim"
        binary_test_status="NOT_RUN"; binary_report=None
        if collection.is_dir() and host_sim.is_file():
            test=run([sys.executable,ROOT/"force_plugin/tools/test_packaged_vst.py","--native-plugin",native,
                      "--arm32-plugin",arm32,"--sdk",sdk,"--collection",collection,"--host-sim",host_sim,
                      "--report",integration_report],cwd=ROOT,check=False)
            print(test.stdout,end="")
            if test.returncode==0 and integration_report.is_file():
                binary_report=json.loads(integration_report.read_text())
                binary_test_status="PASS" if binary_report.get("status")=="PASS" else "FAIL"
            else:
                binary_test_status="FAIL"
                print("Binary-bound package test failed; candidate will remain unplayable.",file=sys.stderr)
                if test.stderr: print(test.stderr,end="",file=sys.stderr)
        else:
            print("Binary-bound package test not run: set TROLLFX_FACTORY_PACKAGE_COLLECTION to a trusted 50-slot collection.",file=sys.stderr)
        abi={"arm32":readelf_info(readelf,arm32,"arm32"),"arm64":readelf_info(readelf,arm64,"arm64")}
        qemu_report_path=ROOT/"docs/ASR10_FORCE_DYNAMIC_EDITOR_V41_ARMV7_QEMU.json"
        arm_qemu_validation={"result":"NOT_TESTED","reason":"no exact-candidate ARMv7 QEMU run was performed"}
        if qemu_report_path.is_file():
            qemu_report=json.loads(qemu_report_path.read_text())
            if (qemu_report.get("status")=="PASS" and qemu_report.get("processed_slots")==50 and
                qemu_report.get("plugin_sha256")==digest(arm32)):
                arm_qemu_validation={"result":"PASS","report":"docs/ASR10_FORCE_DYNAMIC_EDITOR_V41_ARMV7_QEMU.json",
                    "report_sha256":digest(qemu_report_path),"qemu_version":qemu_report.get("qemu_version"),
                    "processed_slots":qemu_report.get("processed_slots"),"binary_sha256":qemu_report.get("plugin_sha256")}
            else:
                arm_qemu_validation={"result":"NOT_TESTED","reason":"historical QEMU report did not match this exact ARM32 binary"}
        # Build a fresh sibling, validate it, then replace the old candidate atomically.
        temp_pkg=Path(tempfile.mkdtemp(prefix=".force-dist-",dir=ROOT/"force_plugin"))
        try:
            out=temp_pkg/plugin_folder
            shutil.copytree(staged_out,out)
            if manifest_data.get("name")=="TROLLfx ASR-10 HALL Reverb V0.3":
                (out/"factory-assets-path.txt").write_text("/media/SSD250g/TROLLfx/ASR10/factory-effects\n")
                shutil.copy2(ROOT/"docs/HALL_V03_PROVISIONAL_MAPPINGS.md",out/"PROVISIONAL_MAPPINGS.txt")
            shutil.copy2(ROOT/"LICENSE",out/"LICENSE")
            shutil.copytree(ROOT/"force_plugin/LICENSES",out/"LICENSES")
            shutil.copy2(ROOT/"force_plugin/README.md",out/"README.txt")
            version=json.loads((out/"plugin.json").read_text())["version"]
            revision=git_value(ROOT,"rev-parse","HEAD")
            origin=git_value(base_sdk,"remote","get-url","origin")
            validation=run([sys.executable,sdk/"tools/validate.py",out],cwd=sdk,check=False)
            print(validation.stdout,end="")
            summary=re.search(r"(\d+) errors?, (\d+) warnings?",validation.stdout)
            if validation.returncode or not summary or int(summary.group(1)) != 0:
                raise RuntimeError("SDK final package validation failed")
            source_hash=source_digest()
            manifest={"schema":"trollfx-force-release-manifest-v1","product":plugin_folder,
              "version":version,"release_channel":"experimental","release_state":"candidate","playable":False,
              "playable_marker_required":"INTEGRATION_STATUS","built_utc":datetime.datetime.now(datetime.timezone.utc).isoformat(),
              "source_commit":revision,"source_inputs_sha256":source_hash,"sdk":{"path":str(base_sdk),"overlay_path":str(sdk),"origin":origin,"commit":sdk_commit,
                "migration_patch":"force_plugin/patches/mpc_plugin_legacy_state_migration.patch",
                "migration_patch_sha256":digest(ROOT/"force_plugin/patches/mpc_plugin_legacy_state_migration.patch"),
                "base_header_sha256":SDK_HEADER_BASE_SHA256,"patched_header_sha256":digest(sdk/"framework"/"mpc_plugin.h"),
                "sdk_generated_q_link_maps":generated_maps,"locked_q_link_maps":locked_q_link_maps},
              "toolchain":{"kind":tc["kind"],"command":tc["command"],"version":tc["version"],"paths":tc.get("paths",{})},
              "engine":{"implementation":"native ES5510 + FactoryRuntime + validated package adapter",
                "compiled_sources":["ASR10FXCollection.cpp","ES5510DSPBackend.cpp","ES5510FactoryPackageProvider.cpp","es5510_factory_runtime.cpp","es5510.cpp"],
                "provider_api":"IValidatedFactoryPackageProvider","production_provider":"local trusted-import index; missing or invalid packages fail closed",
                "binary_bound_native_vst_test":binary_test_status,
                "binary_test_report_sha256":digest(integration_report) if binary_test_status=="PASS" else None,
                "packaged_binary_bound_audio_test":"PASS" if binary_test_status=="PASS" else binary_test_status,
                "playable_release_gate":"BLOCKED_ON_FORCE_EDITOR_VALIDATION" if binary_test_status=="PASS" else "NOT_MET",
                "force_editor_hardware_validation":{"status":"NOT_RUN","required":("Verify the eight paired HALL knobs, provisional cross-DECAY LFD, insert mix and audio response on an Akai Force" if manifest_data.get("name")=="TROLLfx ASR-10 HALL Reverb V0.3" else "Verify static MAIN/EFFECT pages, touch bypass, all Screen/Program Q-Links unassigned, SDK visibleWhen gating, and project state recall on an Akai Force")}},
              "targets":{"native":{"host":platform.machine(),"binary_sha256":digest(native),"host_sim_parameter_dump":"PASS"},**abi},"binaries":{"arm32_sha256":digest(arm32),"arm64_sha256":digest(arm64)},
              "factory_assets_reference":"/media/SSD250g/TROLLfx/ASR10/factory-effects" if manifest_data.get("name")=="TROLLfx ASR-10 HALL Reverb V0.3" else None,
              "arm32_qemu_validation":arm_qemu_validation,
              "build_command":"force_plugin/tools/build_candidate.sh --toolchain auto","package_command":"force_plugin/tools/build_candidate.sh --toolchain auto","sdk_validation":{"result":"PASS","errors":int(summary.group(1)),"warnings":int(summary.group(2)),"command":"tools/validate.py"},
              "licensing":{"project":"GPL-3.0-only","sdk_framework":"MIT","proprietary_factory_payloads_included":False}}
            (out/"release-manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
            if binary_report is not None:
                (out/"binary-validation-report.json").write_text(json.dumps(binary_report,indent=2)+"\n")
            install_note=("Experimental HALL Reverb V0.3; playable remains false. Install as a distinct native SDK plugin directory. Preserve V0.1 and V0.2 for comparison. LFD cross-DECAY relationship is provisional; bandwidth is omitted.\n" if manifest_data.get("name")=="TROLLfx ASR-10 HALL Reverb V0.3" else "BUILD CANDIDATE ONLY — NOT PLAYABLE / DO NOT INSTALL.\nThis package has no approved DSP integration verification marker. Use the repository's opt-in installer only for a playable package.\n")
            (out/"INSTALL.txt").write_text(install_note)
            create_checksums(out)
            # Every candidate gets a new immutable destination. Existing
            # package folders and archives are never renamed, replaced, or
            # deleted by this build path.
            final=immutable_candidate_path(ROOT/"force_plugin/dist",version,source_hash)
            final.parent.mkdir(parents=True,exist_ok=True)
            out.rename(final)
            state=json.loads((final/"release-manifest.json").read_text())
            archive_state="playable" if state.get("release_state")=="playable" else "candidate"
            zip_path=final.parent/(final.name+".zip")
            if zip_path.exists() or zip_path.with_suffix(zip_path.suffix+".sha256").exists():
                raise FileExistsError(f"refusing to overwrite existing candidate archive: {zip_path}")
            if not a.no_zip:
                create_zip(final,zip_path)
            print(f"Packaged {state['release_state']} release: {final}")
            if not a.no_zip: print(f"Archive: {zip_path}")
            print(f"SDK: {base_sdk} @ {sdk_commit} (patched isolated overlay: {sdk})")
            print(f"Toolchain: {tc['command']} ({tc['version']})")
            if integration_report.exists(): integration_report.unlink()
        finally:
            if temp_pkg.exists(): shutil.rmtree(temp_pkg)
    finally:
        shutil.rmtree(stage,ignore_errors=True)
        shutil.rmtree(sdk,ignore_errors=True)
    return 0

if __name__=="__main__":
    try: raise SystemExit(main())
    except (OSError,RuntimeError,ValueError,json.JSONDecodeError) as e:
        print(f"build-release: ERROR: {e}",file=sys.stderr); raise SystemExit(2)
