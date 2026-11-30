#!/usr/bin/env python3
"""Build an immutable experimental ROM-02 44KHZ REVERB package."""
import argparse,hashlib,json,os,shutil,subprocess,sys,tempfile
from pathlib import Path
from build_release import (ROOT,digest,run,discover_sdk,discover_toolchain,
    make_patched_sdk_overlay,readelf_info,create_checksums,create_zip,git_value,
    immutable_candidate_path,unassign_hardware_qlinks,validate_vst_id_registry)

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--sdk');ap.add_argument('--toolchain',choices=('auto','zig','gcc'),default='auto');ap.add_argument('--no-zip',action='store_true');a=ap.parse_args()
 manifest=json.loads((ROOT/'force_plugin/rom02/plugin.json').read_text())
 validate_vst_id_registry(ROOT/'force_plugin/rom02/plugin.json',ROOT/'force_plugin/VST_ID_REGISTRY.json')
 folder=f"{manifest['manufacturer']} - VST - {manifest['name']}"
 sdkbase=discover_sdk(a.sdk);tc=discover_toolchain(sdkbase,a.toolchain);sdk,sdkcommit=make_patched_sdk_overlay(sdkbase)
 stage=Path(tempfile.mkdtemp(prefix='.trollfx-rom02-v01-',dir=sdk/'plugins'))
 try:
  (stage/'src').mkdir();shutil.copy2(ROOT/'force_plugin/rom02/plugin.json',stage/'plugin.json');shutil.copy2(ROOT/'force_plugin/rom02/ui.json',stage/'ui.json');shutil.copytree(ROOT/'force_plugin/assets',stage/'assets')
  sources=['force_plugin/src/ASR1044ReverbPlugin.cpp','force_plugin/src/ASR1044ReverbBackend.cpp','force_plugin/src/ASR1044ReverbPackageProvider.cpp','force_plugin/src/FactoryPackageProvider.cpp','src/es5510.cpp','src/es5510_factory_runtime.cpp']
  headers=['force_plugin/src/ASR1044ReverbBackend.h','force_plugin/src/ASR1044ReverbPackageProvider.h','force_plugin/src/FactoryPackageProvider.h']
  for rel in sources+headers:shutil.copy2(ROOT/rel,stage/'src'/Path(rel).name)
  for rel in ['src/es5510.h','src/es5510_capture.h','include/trollfx/es5510_factory_runtime.hpp','include/trollfx/es5510_factory_registry.hpp','include/trollfx/es5510_rom02_reverb_v01_mappings.hpp','include/trollfx/es5510_hall_decay_control.hpp']:
   dst=stage/'src'/(Path(rel).name if rel.startswith('src/') else 'trollfx/'+Path(rel).name);dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(ROOT/rel,dst)
  shutil.copy2(ROOT/'include/trollfx/stereo_insert_adapter.hpp',stage/'src/trollfx/stereo_insert_adapter.hpp')
  cmd=[sys.executable,sdk/'tools/build.py',stage,'--target','all','--toolchain',('gcc' if tc['kind']=='gcc' else 'zig')]
  cmd += ['--define','TROLLFX_ENABLE_ES5510_DIAGNOSTICS=0']
  if tc['kind'] in ('zig','zig-python'):cmd+=['--zig',tc['arg']]
  b=run(cmd,cwd=sdk,env=tc['env']);print(b.stdout,end='')
  built=stage/'build'/folder;tui=built/'Plugin Skins/TUI.json';qlinks=built/'Plugin Skins/Q-Links.json'
  if not tui.is_file() or not qlinks.is_file():raise RuntimeError('SDK-generated ROM-02 skin missing TUI or Q-Links')
  run([sys.executable,ROOT/'force_plugin/tools/layout_rom02_v01_skin.py',tui],cwd=ROOT)
  td=json.loads(tui.read_text());tabs=td.get('pageData',{}).get('tabs',[])
  if len(tabs)!=1 or tabs[0].get('tabName')!='44KHZ':raise RuntimeError(f'unexpected ROM-02 tabs: {[t.get("tabName") for t in tabs]}')
  qd=json.loads(qlinks.read_text());unassign_hardware_qlinks(qd);qlinks.write_text(json.dumps(qd,indent=2)+'\n')
  found=[]
  for comp in tabs[0].get('componentDefinition',{}).get('componentsData',[]):
   for binding in comp.get('handle remapping',{}).get('map',[]):
    val=binding.get('value','')
    if val.startswith('Parameter '):found.append(int(val.split()[1]))
  if sorted(set(found))!=list(range(9)):raise RuntimeError(f'ROM-02 generated skin bindings differ: {found}')
  slug=''.join(ch.lower() if ch.isalnum() else '-' for ch in manifest['name']).strip('-')
  while '--' in slug:slug=slug.replace('--','-')
  catalog=stage/'build/native'/(slug+'.so');out32=built/manifest['file32'];out64=built/manifest['file64']
  if not all(p.is_file() for p in (catalog,out32,out64)):raise RuntimeError('SDK did not emit native, ARM32 and ARM64 binaries')
  readelf=shutil.which('readelf') or shutil.which('arm-linux-gnueabihf-readelf')
  if not readelf:raise RuntimeError('readelf unavailable')
  abi32=readelf_info(readelf,out32,'arm32');abi64=readelf_info(readelf,out64,'arm64')
  validation=run([sys.executable,sdk/'tools/validate.py',built],cwd=sdk,check=False);print(validation.stdout,end='')
  if validation.returncode:raise RuntimeError('SDK ROM-02 package validation failed')
  asset_collection=Path(os.environ.get('TROLLFX_FACTORY_PACKAGE_COLLECTION','/home/gamer/research/private-results/asr10-all-50-effects/validated-packages'))
  tmp=Path(tempfile.mkdtemp(prefix='rom02-audio-v01-'))
  try:
   assets=tmp/'FactoryAssets';run([sys.executable,ROOT/'force_plugin/tools/prepare_force_assets.py',asset_collection,assets],cwd=ROOT)
   cxx=shutil.which('g++') or shutil.which('c++')
   if not cxx:raise RuntimeError('native C++ compiler unavailable')
   testbin=tmp/'rom02-vst-audio-v01'
   run([cxx,'-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-I'+str(sdkbase/'framework'),ROOT/'tests/rom02_vst_audio_v01.cpp','-ldl','-o',testbin])
   env=os.environ.copy();env['TROLLFX_FACTORY_PACKAGES_DIR']=str(assets)
   audio=run([testbin,catalog],env=env,cwd=ROOT,check=False);print(audio.stdout,end='')
   if audio.returncode:raise RuntimeError('ROM-02 native audio check failed: '+audio.stdout)
   audio_report={'result':'PASS','test':'tests/rom02_vst_audio_v01.cpp','native_binary_sha256':digest(catalog),'asset_index_sha256':digest(assets/'provider-index.tsv'),'output':audio.stdout}
  finally:shutil.rmtree(tmp,ignore_errors=True)
  candidate_tmp=Path(tempfile.mkdtemp(prefix='.rom02-candidate-',dir=ROOT/'force_plugin'))
  try:
   pkg=candidate_tmp/folder;shutil.copytree(built,pkg)
   (pkg/'factory-assets-path.txt').write_text('/media/SSD250g/TROLLfx/ASR10/factory-effects\n')
   shutil.copy2(ROOT/'LICENSE',pkg/'LICENSE');shutil.copytree(ROOT/'force_plugin/LICENSES',pkg/'LICENSES');shutil.copy2(ROOT/'force_plugin/README.md',pkg/'README.txt')
   inputs=sources+headers+['include/trollfx/stereo_insert_adapter.hpp','include/trollfx/es5510_rom02_reverb_v01_mappings.hpp','include/trollfx/es5510_factory_runtime.hpp','include/trollfx/es5510_factory_registry.hpp','include/trollfx/es5510_hall_decay_control.hpp','src/es5510.cpp','src/es5510_factory_runtime.cpp','src/es5510.h','src/es5510_capture.h','force_plugin/rom02/plugin.json','force_plugin/rom02/ui.json','force_plugin/tools/layout_rom02_v01_skin.py','force_plugin/tools/build_rom02_v01.py','force_plugin/tools/prepare_force_assets.py','tests/rom02_vst_audio_v01.cpp']
   sh=hashlib.sha256()
   for rel in sorted(set(inputs)):sh.update(rel.encode()+b'\0');sh.update((ROOT/rel).read_bytes())
   source_hash=sh.hexdigest();source_commit=git_value(ROOT,'rev-parse','HEAD')
   (pkg/'binary-validation-report.json').write_text(json.dumps(audio_report,indent=2)+'\n')
   package_files={p.relative_to(pkg).as_posix():digest(p) for p in sorted(pkg.rglob('*')) if p.is_file() and p.name not in ('SHA256SUMS','release-manifest.json')}
   controls={
    'DECAY TIME':'0..99; ROM-02 capture 39->40; five-register joint map with LOW FREQ DECAY; provisional extrapolation outside anchor',
    'LOW FREQ DECAY':'-99..+99; ROM-02 capture +6->+7 at DECAY 39; packed high byte in GPR 0x6C; provisional signed offset outside anchor',
    'DIFFUSION':'0..99; ROM-02 capture 50->51; registers 07/08/0A; provisional local-slope extension',
    'HI FREQ DAMPING':'0..99; ROM-02 capture 50->51; registers 00/01; provisional local-slope extension',
    'HI FREQ BANDWIDTH':'0..99; ROM-02 capture 50->51; registers 03/02; provisional local-slope extension',
    'DETUNE RATE':'0..99; ROM-02 capture 20->21; register 6A; provisional local-slope extension',
    'DETUNE AMT':'0..99; ROM-02 capture 4->5; register 6D; provisional local-slope extension',
    'PRE-DELAY TIME':'0..500 ms; ROM-02 capture 0->1; registers 10/13; provisional local-slope extension',
    'Mix':'0..100% stereo insert'}
   anchors={
    'DECAY TIME':{'display_transition':[39,40],'ordered_writes':[{'gpr':'0x6E','before':'0x320000','after':'0x330000'},{'gpr':'0x6C','before':'0x080032','after':'0x080033'},{'gpr':'0x04','before':'0x320000','after':'0x330000'},{'gpr':'0x05','before':'0xCE0000','after':'0xCD0000'},{'gpr':'0x06','before':'0x6C77FF','after':'0x6BADFF'}]},
    'LOW FREQ DECAY':{'display_transition':['+6','+7'],'decay_display':39,'ordered_writes':[{'gpr':'0x6E','value':'0x320000'},{'gpr':'0x6C','before':'0x080032','after':'0x090032'},{'gpr':'0x04','value':'0x320000'},{'gpr':'0x05','value':'0xCE0000'},{'gpr':'0x06','value':'0x6C77FF'}]},
    'DIFFUSION':{'display_transition':[50,51],'ordered_writes':[{'gpr':'0x07','before':'0x400000','after':'0x410000'},{'gpr':'0x08','before':'0xC00000','after':'0xBF0000'},{'gpr':'0x0A','before':'0x5FFFFF','after':'0x5EFDFF'}]},
    'HI FREQ DAMPING':{'display_transition':[50,51],'ordered_writes':[{'gpr':'0x00','before':'0x400000','after':'0x410000'},{'gpr':'0x01','before':'0x3FFFFF','after':'0x3EFFFF'}]},
    'HI FREQ BANDWIDTH':{'display_transition':[50,51],'ordered_writes':[{'gpr':'0x03','before':'0x400000','after':'0x410000'},{'gpr':'0x02','before':'0x3FFFFF','after':'0x3EFFFF'}]},
    'DETUNE RATE':{'display_transition':[20,21],'ordered_writes':[{'gpr':'0x6A','before':'0x0003D7','after':'0x00049C'}]},
    'DETUNE AMT':{'display_transition':[4,5],'ordered_writes':[{'gpr':'0x6D','before':'0x000300','after':'0x000380'}]},
    'PRE-DELAY TIME':{'display_transition':[0,1],'ordered_writes':[{'gpr':'0x10','before':'0x470000','after':'0x472C00'},{'gpr':'0x13','before':'0x819A00','after':'0x81C600'}]}}
   info={'schema':'trollfx-rom02-reverb-experimental-candidate-v1','product':folder,'version':'0.1.0','release_channel':'experimental','playable':False,'source_commit':source_commit,'source_inputs_sha256':source_hash,'sdk_commit':sdkcommit,'factory_effect':{'slot':2,'name':'44KHZ REVERB','variation':1,'active_program_words':60,'end_word':59,'program_sha256':'12119e86d4d232ab7d7ab4278e9c9dbed9db19a6b6eb352bfb29441181da4486','reference_rate_hz':44100.0},'controls':controls,'mapping_anchors':anchors,'mapping_evidence':'ROM-02-specific OS 3.53 Variation 1 parameter pilot and reversible one-step captures. DECAY/LOW FREQ DECAY share a packed GPR 0x6C; exact parameter-dependent anchors are captured above. Full ranges beyond those anchors use provisional extrapolations and await hardware listening. No ROOM or HALL coefficient/register maps were reused.','omitted_controls':[],'binaries':{'arm32_sha256':digest(out32),'arm64_sha256':digest(out64),'native_sha256':digest(catalog)},'abi':{'arm32':abi32,'arm64':abi64},'package_files_sha256':package_files,'validation':{'sdk_package':'PASS','generated_skin':'PASS','native_audio':'PASS','native_audio_report':audio_report,'physical_force':'NOT_RUN'},'assets':'original validated ROM-02 program/checkpoint/events remain in external factory asset tree; no proprietary payload packaged'}
   (pkg/'release-manifest.json').write_text(json.dumps(info,indent=2)+'\n');create_checksums(pkg)
   dest=immutable_candidate_path(ROOT/'force_plugin/dist',manifest['version'],source_hash);dest.parent.mkdir(parents=True,exist_ok=True);pkg.rename(dest)
   if not a.no_zip:create_zip(dest,dest.with_suffix('.zip'))
   print('Candidate:',dest);print('ARM32 SHA-256:',digest(dest/manifest['file32']));print('ARM64 SHA-256:',digest(dest/manifest['file64']));print('Native SHA-256:',info['binaries']['native_sha256'])
  finally:shutil.rmtree(candidate_tmp,ignore_errors=True)
 finally:shutil.rmtree(stage,ignore_errors=True);shutil.rmtree(sdk,ignore_errors=True)
if __name__=='__main__':main()
