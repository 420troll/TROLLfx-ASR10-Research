#!/usr/bin/env python3
"""Build an immutable experimental ROOM V0.2 Akai Force package."""
import argparse, datetime, hashlib, json, os, shutil, subprocess, sys, tempfile
from pathlib import Path
from build_release import (ROOT, digest, run, discover_sdk, discover_toolchain,
    make_patched_sdk_overlay, readelf_info, create_checksums, create_zip, git_value,
    immutable_candidate_path, unassign_hardware_qlinks, validate_vst_id_registry)

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--sdk'); ap.add_argument('--toolchain',choices=('auto','zig','gcc'),default='auto'); ap.add_argument('--no-zip',action='store_true'); a=ap.parse_args()
    manifest_data=json.loads((ROOT/'force_plugin/plugin.json').read_text())
    definition_path=ROOT/'force_plugin/effect-definitions/room-v02.json'
    validate_vst_id_registry(ROOT/'force_plugin/plugin.json',ROOT/'force_plugin/VST_ID_REGISTRY.json')
    folder=f"{manifest_data['manufacturer']} - VST - {manifest_data['name']}"
    sdkbase=discover_sdk(a.sdk); tc=discover_toolchain(sdkbase,a.toolchain); sdk,sdkcommit=make_patched_sdk_overlay(sdkbase)
    stage=Path(tempfile.mkdtemp(prefix='.trollfx-room-v02-',dir=sdk/'plugins'))
    try:
        (stage/'src').mkdir(); shutil.copy2(ROOT/'force_plugin/plugin.json',stage/'plugin.json'); shutil.copytree(ROOT/'force_plugin/assets',stage/'assets')
        run([sys.executable,ROOT/'force_plugin/tools/generate_ui_from_definition.py','--definition',definition_path,'--plugin',ROOT/'force_plugin/plugin.json','--registry',ROOT/'force_plugin/VST_ID_REGISTRY.json','--check-ui',ROOT/'force_plugin/ui.json','--check-header',ROOT/'force_plugin/src/room_parameters_generated.hpp','--write-ui',stage/'ui.json','--write-header',stage/'src/room_parameters_generated.hpp'],cwd=ROOT)
        sources=['force_plugin/src/ASR10RoomPlugin.cpp','force_plugin/src/ASR10RoomBackend.cpp','force_plugin/src/ASR10RoomPackageProvider.cpp','force_plugin/src/FactoryPackageProvider.cpp','src/es5510.cpp','src/es5510_factory_runtime.cpp']
        for rel in sources: shutil.copy2(ROOT/rel,stage/'src'/Path(rel).name)
        for rel in ['force_plugin/src/ASR10RoomBackend.h','force_plugin/src/ASR10RoomPackageProvider.h','force_plugin/src/FactoryPackageProvider.h']:
            shutil.copy2(ROOT/rel,stage/'src'/Path(rel).name)
        for rel in ['src/es5510.h','src/es5510_capture.h','include/trollfx/es5510_factory_runtime.hpp','include/trollfx/es5510_factory_registry.hpp','include/trollfx/es5510_room_v01_maps.hpp','include/trollfx/es5510_room_v02_mappings.hpp','include/trollfx/es5510_hall_decay_control.hpp']:
            dst=stage/'src'/(Path(rel).name if rel.startswith('src/') else 'trollfx/'+Path(rel).name); dst.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(ROOT/rel,dst)
        shutil.copy2(ROOT/'include/trollfx/stereo_insert_adapter.hpp',stage/'src/trollfx/stereo_insert_adapter.hpp')
        cmd=[sys.executable,sdk/'tools/build.py',stage,'--target','all','--toolchain',('gcc' if tc['kind']=='gcc' else 'zig')]
        cmd += ['--define','TROLLFX_ENABLE_ES5510_DIAGNOSTICS=0']
        if tc['kind'] in ('zig','zig-python'): cmd+=['--zig',tc['arg']]
        b=run(cmd,cwd=sdk,env=tc['env']); print(b.stdout,end='')
        built=stage/'build'/folder; tui=built/'Plugin Skins/TUI.json'; qlinks=built/'Plugin Skins/Q-Links.json'
        if not tui.is_file() or not qlinks.is_file(): raise RuntimeError('SDK-generated skin missing TUI or Q-Links')
        run([sys.executable,ROOT/'force_plugin/tools/layout_room_v02_skin.py',tui],cwd=ROOT)
        # Validate all nine generated touchscreen bindings.
        td=json.loads(tui.read_text()); tabs=td.get('pageData',{}).get('tabs',[])
        if len(tabs)!=1 or tabs[0].get('tabName')!='ROOM': raise RuntimeError(f'unexpected ROOM tabs: {[x.get("tabName") for x in tabs]}')
        qd=json.loads(qlinks.read_text()); unassign_hardware_qlinks(qd); qlinks.write_text(json.dumps(qd,indent=2)+'\n')
        found=[]
        for comp in tabs[0].get('componentDefinition',{}).get('componentsData',[]):
            for binding in comp.get('handle remapping',{}).get('map',[]):
                val=binding.get('value','')
                if val.startswith('Parameter '): found.append(int(val.split()[1]))
        if sorted(set(found))!=list(range(9)): raise RuntimeError(f'generated ROOM skin parameter bindings differ: {found}')
        slug=''.join(ch.lower() if ch.isalnum() else '-' for ch in manifest_data['name']).strip('-')
        while '--' in slug: slug=slug.replace('--','-')
        catalog=stage/'build'/'native'/(slug+'.so')
        out32=built/manifest_data['file32']; out64=built/manifest_data['file64']
        if not catalog.is_file() or not out32.is_file() or not out64.is_file(): raise RuntimeError('SDK did not emit native, ARM32 and ARM64 binaries')
        readelf=shutil.which('readelf') or shutil.which('arm-linux-gnueabihf-readelf')
        if not readelf: raise RuntimeError('readelf unavailable')
        abi32=readelf_info(readelf,out32,'arm32'); abi64=readelf_info(readelf,out64,'arm64')
        validation=run([sys.executable,sdk/'tools/validate.py',built],cwd=sdk,check=False); print(validation.stdout,end='')
        if validation.returncode: raise RuntimeError('SDK package validation failed')
        asset_collection=Path(os.environ.get('TROLLFX_FACTORY_PACKAGE_COLLECTION','/home/gamer/research/private-results/asr10-all-50-effects/validated-packages'))
        audio_tmp=Path(tempfile.mkdtemp(prefix='room-audio-v02-'))
        try:
            assets=audio_tmp/'FactoryAssets'
            run([sys.executable,ROOT/'force_plugin/tools/prepare_force_assets.py',asset_collection,assets],cwd=ROOT)
            cxx=shutil.which('g++') or shutil.which('c++')
            if not cxx: raise RuntimeError('native C++ compiler unavailable for plugin audio check')
            testbin=audio_tmp/'room-vst-audio-v02'
            run([cxx,'-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-I'+str(sdkbase/'framework'),ROOT/'tests/room_vst_audio_v02.cpp','-ldl','-o',testbin])
            testenv=os.environ.copy(); testenv['TROLLFX_FACTORY_PACKAGES_DIR']=str(assets)
            audio=run([testbin,catalog],env=testenv,cwd=ROOT,check=False)
            print(audio.stdout,end='')
            if audio.returncode: raise RuntimeError('ROOM native VST audio validation failed: '+audio.stdout)
            audio_report={'result':'PASS','test':'tests/room_vst_audio_v02.cpp','native_binary_sha256':digest(catalog),'asset_index_sha256':digest(assets/'provider-index.tsv'),'output':audio.stdout}
        finally: shutil.rmtree(audio_tmp,ignore_errors=True)
        candidate_tmp=Path(tempfile.mkdtemp(prefix='.room-candidate-',dir=ROOT/'force_plugin'))
        try:
            pkg=candidate_tmp/folder; shutil.copytree(built,pkg)
            (pkg/'factory-assets-path.txt').write_text('/media/SSD250g/TROLLfx/ASR10/factory-effects\n')
            shutil.copy2(ROOT/'LICENSE',pkg/'LICENSE'); shutil.copytree(ROOT/'force_plugin/LICENSES',pkg/'LICENSES'); shutil.copy2(ROOT/'force_plugin/README.md',pkg/'README.txt')
            sha=hashlib.sha256()
            inputs=sources+['force_plugin/src/room_parameters_generated.hpp','force_plugin/src/ASR10RoomBackend.h','force_plugin/src/ASR10RoomPackageProvider.h','force_plugin/src/FactoryPackageProvider.h','include/trollfx/stereo_insert_adapter.hpp','include/trollfx/es5510_room_v01_maps.hpp','include/trollfx/es5510_room_v02_mappings.hpp','include/trollfx/es5510_hall_decay_control.hpp','tools/generate_room_decay_map.py','force_plugin/plugin.json','force_plugin/effect-definitions/room-v02.json','force_plugin/effect-definitions/schema-v1.json','force_plugin/tools/generate_ui_from_definition.py','force_plugin/tools/build_room_v02.py','force_plugin/tools/prepare_force_assets.py','tests/room_vst_audio_v02.cpp','src/es5510.cpp','src/es5510_factory_runtime.cpp','include/trollfx/es5510_factory_runtime.hpp','include/trollfx/es5510_factory_registry.hpp','src/es5510.h','src/es5510_capture.h']
            for rel in sorted(set(inputs)): sha.update(rel.encode()+b'\0'); sha.update((ROOT/rel).read_bytes())
            src_hash=sha.hexdigest(); source_commit=git_value(ROOT,'rev-parse','HEAD')
            (pkg/'binary-validation-report.json').write_text(json.dumps(audio_report,indent=2)+'\n')
            shutil.copy2(definition_path,pkg/'effect-definition.json')
            rel={p.relative_to(pkg).as_posix():digest(p) for p in sorted(pkg.rglob('*')) if p.is_file() and p.name not in ('SHA256SUMS','release-manifest.json')}
            info={'schema':'trollfx-room-experimental-candidate-v1','product':folder,'version':'0.2.0','release_channel':'experimental','playable':False,'source_commit':source_commit,'source_inputs_sha256':src_hash,'sdk_commit':sdkcommit,'factory_effect':{'slot':3,'name':'ROOM REVERB','variation':1,'program_sha256':'e9b5a1e019417679aef17c31754e09812640c94156fb5c0aeb4e3e4286416d43','reference_rate_hz':29761.895},'controls':{'DECAY TIME':'captured direction-sensitive 0..99, OS 3.53 ROM-03 VAR1','LOW FREQ DECAY':'-99..+99; ROOM capture +6/+7 anchor; provisional signed-byte extension','DIFFUSION':'0..99; ROOM capture 50/51 anchor; provisional local-slope extension','HI FREQ DAMPING':'0..99; ROOM capture 9/10 anchor; provisional local-slope extension','HI FREQ BANDWIDTH':'0..99; ROOM capture 84/85 anchor; provisional local-slope extension','DETUNE RATE':'0..99; ROOM capture 26/27 anchor; provisional local-slope extension','DETUNE AMT':'0..99; ROOM capture 8/9 anchor; provisional local-slope extension','PRE-DELAY TIME':'0..500 ms; ROOM capture 1/2 anchor; provisional local-slope extension','Mix':'0..100% stereo insert'},'omitted_controls':[],'mapping_evidence':'Captured ROM-03 Variation 1 adjacent transitions from private ROOM pilot; only DECAY has a full direction-sensitive table. Other controls use disclosed provisional extrapolations and require hardware listening.','binaries':{'arm32_sha256':digest(out32),'arm64_sha256':digest(out64),'native_sha256':digest(catalog)},'abi':{'arm32':abi32,'arm64':abi64},'package_files_sha256':rel,'validation':{'sdk_package':'PASS','generated_skin':'PASS','native_audio':'PASS','native_audio_report':audio_report,'physical_force':'NOT_RUN'},'assets':'external validated factory assets; no proprietary program payload packaged'}
            (pkg/'release-manifest.json').write_text(json.dumps(info,indent=2)+'\n'); create_checksums(pkg)
            vpath=immutable_candidate_path(ROOT/'force_plugin/dist',manifest_data['version'],src_hash)
            vpath.parent.mkdir(parents=True,exist_ok=True); pkg.rename(vpath)
            if not a.no_zip: create_zip(vpath,vpath.with_suffix('.zip'))
            print('Candidate:',vpath); print('ARM32 SHA-256:',digest(vpath/manifest_data['file32'])); print('ARM64 SHA-256:',digest(vpath/manifest_data['file64'])); print('Native SHA-256:',info['binaries']['native_sha256'])
        finally: shutil.rmtree(candidate_tmp,ignore_errors=True)
    finally: shutil.rmtree(stage,ignore_errors=True); shutil.rmtree(sdk,ignore_errors=True)
if __name__=='__main__': main()
