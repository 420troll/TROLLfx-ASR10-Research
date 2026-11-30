#!/usr/bin/env python3
"""Build immutable ROM-17 SMALL PLATE V0.3 with the captured directional balance mapping."""
import argparse, datetime, hashlib, json, os, shutil, subprocess, sys, tempfile
from pathlib import Path
from build_release import (ROOT, digest, run, discover_sdk, discover_toolchain,
    make_patched_sdk_overlay, readelf_info, create_checksums, create_zip,
    git_value, immutable_candidate_path, unassign_hardware_qlinks, validate_vst_id_registry,
    build_sdk_targets)

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--sdk'); ap.add_argument('--toolchain',choices=('auto','zig','gcc'),default='auto'); ap.add_argument('--no-zip',action='store_true'); a=ap.parse_args()
    manifest=json.loads((ROOT/'force_plugin/small_plate_v03/plugin.json').read_text())
    validate_vst_id_registry(ROOT/'force_plugin/small_plate_v03/plugin.json',ROOT/'force_plugin/VST_ID_REGISTRY.json')
    definition_path=ROOT/'force_plugin/effect-definitions/small-plate-v03.json'
    definition=json.loads(definition_path.read_text())
    if definition['uid']!=manifest['uid'] or definition['factory']['slot']!=17:
        raise RuntimeError('SMALL PLATE effect definition and plugin metadata disagree')
    folder=f"{manifest['manufacturer']} - VST - {manifest['name']}"
    sdkbase=discover_sdk(a.sdk); tc=discover_toolchain(sdkbase,a.toolchain); sdk,sdkcommit=make_patched_sdk_overlay(sdkbase)
    stage=Path(tempfile.mkdtemp(prefix='.trollfx-small-plate-v03-',dir=sdk/'plugins'))
    try:
        (stage/'src').mkdir(); shutil.copy2(ROOT/'force_plugin/small_plate_v03/plugin.json',stage/'plugin.json'); shutil.copytree(ROOT/'force_plugin/assets',stage/'assets')
        run([sys.executable,ROOT/'force_plugin/tools/generate_ui_from_definition.py','--definition',definition_path,'--plugin',ROOT/'force_plugin/small_plate_v03/plugin.json','--registry',ROOT/'force_plugin/VST_ID_REGISTRY.json','--check-ui',ROOT/'force_plugin/small_plate_v03/ui.json','--check-header',ROOT/'force_plugin/src/small_plate_v03_parameters_generated.hpp','--write-ui',stage/'ui.json','--write-header',stage/'src/small_plate_parameters_generated.hpp'],cwd=ROOT)
        sources=['force_plugin/src/SmallPlatePlugin.cpp','force_plugin/src/SmallPlateBackend.cpp','force_plugin/src/FactoryPackageProvider.cpp','src/es5510.cpp','src/es5510_factory_runtime.cpp','src/small_plate_effect_controller.cpp']
        headers=['force_plugin/src/SmallPlateBackend.h','force_plugin/src/FactoryPackageProvider.h']
        for rel in sources+headers: shutil.copy2(ROOT/rel,stage/'src'/Path(rel).name)
        (stage/'src/small_plate_build_config.h').write_text("""#define TROLLFX_SMALL_PLATE_PLUGIN_NAME \"TROLLfx ASR10 PLATE V0.3\"
#define TROLLFX_SMALL_PLATE_VERSION 300
#define TROLLFX_SMALL_PLATE_PLUGIN_UID MPC_FOURCC('T','R','P','2')
#define TROLLFX_SMALL_PLATE_GENERATED_NAMESPACE trp2
""")
        for rel in ['src/es5510.h','src/es5510_capture.h','include/trollfx/es5510_factory_runtime.hpp','include/trollfx/es5510_factory_registry.hpp','include/trollfx/effect_controller.hpp','include/trollfx/es5510_hall_decay_control.hpp','include/trollfx/small_plate_effect_controller.hpp','include/trollfx/es5510_small_plate_mappings.hpp','include/trollfx/small_plate_balance_table.hpp']:
            dst=stage/'src'/(Path(rel).name if rel.startswith('src/') else 'trollfx/'+Path(rel).name); dst.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(ROOT/rel,dst)
        shutil.copy2(ROOT/'include/trollfx/stereo_insert_adapter.hpp',stage/'src/trollfx/stereo_insert_adapter.hpp')
        build=build_sdk_targets(sdk,stage,tc); print(build.stdout,end='')
        built=stage/'build'/folder; tui=built/'Plugin Skins/TUI.json'; qlinks=built/'Plugin Skins/Q-Links.json'
        if not tui.is_file() or not qlinks.is_file(): raise RuntimeError('SDK-generated skin missing TUI or Q-Links')
        run([sys.executable,ROOT/'force_plugin/tools/layout_small_plate_v01_skin.py',tui],cwd=ROOT)
        generated=json.loads(tui.read_text()); tabs=generated.get('pageData',{}).get('tabs',[])
        if [t.get('tabName') for t in tabs]!=['REVERB','EARLY']: raise RuntimeError('generated skin is not the two-page REVERB/EARLY layout')
        qd=json.loads(qlinks.read_text()); unassign_hardware_qlinks(qd); qlinks.write_text(json.dumps(qd,indent=2)+'\n')
        slug=''.join(ch.lower() if ch.isalnum() else '-' for ch in manifest['name']).strip('-')
        while '--' in slug: slug=slug.replace('--','-')
        catalog=stage/'build'/'native'/(slug+'.so'); out32=built/manifest['file32']; out64=built/manifest['file64']
        if not all(p.is_file() for p in (catalog,out32,out64)): raise RuntimeError('SDK did not emit native, ARM32 and ARM64 binaries')
        readelf=shutil.which('readelf') or shutil.which('arm-linux-gnueabihf-readelf')
        if not readelf: raise RuntimeError('readelf unavailable')
        abi32=readelf_info(readelf,out32,'arm32'); abi64=readelf_info(readelf,out64,'arm64')
        validation=run([sys.executable,sdk/'tools/validate.py',built],cwd=sdk,check=False); print(validation.stdout,end='')
        if validation.returncode: raise RuntimeError('SDK package validation failed')
        asset_collection=Path(os.environ.get('TROLLFX_FACTORY_PACKAGE_COLLECTION','/home/gamer/research/private-results/asr10-all-50-effects/validated-packages'))
        audio_tmp=Path(tempfile.mkdtemp(prefix='small-plate-v03-audio-'))
        try:
            assets=audio_tmp/'FactoryAssets'
            run([sys.executable,ROOT/'force_plugin/tools/prepare_force_assets.py',asset_collection,assets],cwd=ROOT)
            cxx=shutil.which('g++') or shutil.which('c++')
            if not cxx: raise RuntimeError('native C++ compiler unavailable for audio check')
            testbin=audio_tmp/'small-plate-vst-audio-v03'
            run([cxx,'-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-I'+str(sdkbase/'framework'),ROOT/'tests/small_plate_vst_audio_v03.cpp','-ldl','-o',testbin])
            env=os.environ.copy(); env['TROLLFX_FACTORY_PACKAGES_DIR']=str(assets)
            audio=run([testbin,catalog],env=env,cwd=ROOT,check=False); print(audio.stdout,end='')
            if audio.returncode: raise RuntimeError('SMALL PLATE V0.3 exact native VST audio validation failed: '+audio.stdout)
            audio_report={'result':'PASS','test':'tests/small_plate_vst_audio_v03.cpp','native_binary_sha256':digest(catalog),'asset_index_sha256':digest(assets/'provider-index.tsv'),'output':audio.stdout}
        finally: shutil.rmtree(audio_tmp,ignore_errors=True)
        candidate_tmp=Path(tempfile.mkdtemp(prefix='.small-plate-candidate-',dir=ROOT/'force_plugin'))
        try:
            pkg=candidate_tmp/folder; shutil.copytree(built,pkg)
            shutil.copy2(definition_path,pkg/'effect-definition.json')
            (pkg/'factory-assets-path.txt').write_text('/media/SSD250g/TROLLfx/ASR10/factory-effects\n')
            shutil.copy2(ROOT/'LICENSE',pkg/'LICENSE'); shutil.copytree(ROOT/'force_plugin/LICENSES',pkg/'LICENSES'); shutil.copy2(ROOT/'force_plugin/README.md',pkg/'README.txt')
            inputs=sources+headers+['force_plugin/src/small_plate_v03_parameters_generated.hpp','include/trollfx/es5510_small_plate_mappings.hpp','include/trollfx/small_plate_balance_table.hpp','include/trollfx/small_plate_effect_controller.hpp','include/trollfx/effect_controller.hpp','src/es5510.cpp','src/es5510.h','src/es5510_capture.h','src/es5510_factory_runtime.cpp','include/trollfx/es5510_factory_runtime.hpp','include/trollfx/es5510_factory_registry.hpp','include/trollfx/es5510_hall_decay_control.hpp','include/trollfx/stereo_insert_adapter.hpp','force_plugin/small_plate_v03/plugin.json','force_plugin/small_plate_v03/ui.json','force_plugin/effect-definitions/small-plate-v03.json','force_plugin/effect-definitions/schema-v1.json','force_plugin/tools/generate_ui_from_definition.py','force_plugin/VST_ID_REGISTRY.json','force_plugin/tools/layout_small_plate_v01_skin.py','force_plugin/tools/build_small_plate_v03.py','force_plugin/tools/prepare_force_assets.py','force_plugin/patches/mpc_plugin_legacy_state_migration.patch','force_plugin/tools/build_release.py','tests/small_plate_vst_audio_v03.cpp']
            h=hashlib.sha256()
            for rel in sorted(set(inputs)): h.update(rel.encode()+b'\0'); h.update((ROOT/rel).read_bytes())
            source_hash=h.hexdigest()
            (pkg/'binary-validation-report.json').write_text(json.dumps(audio_report,indent=2)+'\n')
            files={p.relative_to(pkg).as_posix():digest(p) for p in sorted(pkg.rglob('*')) if p.is_file() and p.name not in ('SHA256SUMS','release-manifest.json')}
            info={'schema':'trollfx-small-plate-experimental-candidate-v1','product':folder,'version':'0.3.0','release_channel':'experimental','playable':False,'source_commit':git_value(ROOT,'rev-parse','HEAD'),'source_inputs_sha256':source_hash,'sdk_commit':sdkcommit,'effect_definition_sha256':digest(definition_path),'vst_id_registry_sha256':digest(ROOT/'force_plugin/VST_ID_REGISTRY.json'),'factory_effect':{'slot':17,'name':'SMALL PLATE','variation':1,'program_sha256':'784a67346a1c850ee6d5e78d0168a0230149fc19b41dda81ff7ab4b69f3ec72b','active_program_words':89,'reference_rate_hz':29761.895,'routing':{'host_serial':'0x48','input_port':2,'output_port':1}},'controls':{'DECAY TIME':'0.2..100.0 s; captured 0.71/0.73 s coefficient anchors; bounded provisional piecewise mapping on GPR 0x6e','PREDELAY TIME':'0..500 ms; captured 0/1 ms ordered GPR 0x37/0x22 anchors; bounded linear extrapolation','HF DAMPING':'0..99; captured 0/1 ordered GPR 0x6d/0x6c anchors; bounded linear extrapolation','HF BANDWIDTH':'1..99; matched captured 99/98 states write GPR 0x73/0x74 and restore; bounded linear extrapolation','DIFFUS1':'0..99; captured 79/80 GPR 0x75/0x76 anchor; bounded linear extrapolation','DIFFUS2':'0..99; captured 87/88 GPR 0x77/0x89 anchor; bounded linear extrapolation','DECAY DEFINITION':'0..99; captured 51/52 GPR 0x71/0x72 anchor; bounded linear extrapolation','ER LEV 1..4':'-99..+99; captured 0/+1 anchors on separate GPR 0xa0..0xa3; signed bounded extrapolation','L/R BALANCE':'-99..+99; complete ROM-17 OS 3.53 variation-1 displayed-value register-pair capture on GPR 0xa5 then 0xa4, with separate increasing/decreasing tables for direction-dependent duplicate states','Mix':'0..100% host stereo insert'},'omitted_controls':['modulation source/destination/amount routing fields; not part of the captured direct algorithm control map'],'mapping_evidence':'L/R BALANCE uses a captured OS 3.53 ROM-17 variation-1 coefficient-pair table for all displayed values in both directions. Other non-anchor parameter mappings remain provisional; no general original-fidelity claim.','binaries':{'arm32_sha256':digest(out32),'arm64_sha256':digest(out64),'native_sha256':digest(catalog)},'abi':{'arm32':abi32,'arm64':abi64},'package_files_sha256':files,'validation':{'sdk_package':'PASS','generated_skin':'PASS','native_audio':'PASS','native_audio_report':audio_report,'physical_force':'NOT_RUN'},'assets':'external validated factory assets; no proprietary program payload is packaged'}
            (pkg/'release-manifest.json').write_text(json.dumps(info,indent=2)+'\n'); create_checksums(pkg)
            vpath=immutable_candidate_path(ROOT/'force_plugin/dist',manifest['version'],source_hash)
            vpath.parent.mkdir(parents=True,exist_ok=True); pkg.rename(vpath)
            if not a.no_zip: create_zip(vpath,vpath.with_suffix('.zip'))
            print('Candidate:',vpath); print('ARM32 SHA-256:',digest(vpath/manifest['file32'])); print('ARM64 SHA-256:',digest(vpath/manifest['file64']))
        finally: shutil.rmtree(candidate_tmp,ignore_errors=True)
    finally: shutil.rmtree(stage,ignore_errors=True); shutil.rmtree(sdk,ignore_errors=True)
if __name__=='__main__':
    try: main()
    except (OSError,RuntimeError,ValueError,json.JSONDecodeError) as e:
        print(f'build-small-plate-v03: ERROR: {e}',file=sys.stderr); raise SystemExit(2)
