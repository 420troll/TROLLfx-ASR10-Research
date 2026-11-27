"""Focused real-VST2 integration tests; requires local validated factory packages."""
import os, sys, unittest, math, hashlib, struct, io, wave, json, threading, http.server, subprocess, tempfile, csv
from pathlib import Path
HERE=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(HERE))
from build import build,sdk_path
from bridge import VSTBridge
from skin_model import load_skin
from render import layout_report
from server import SKIN,ROUTES,EFFECT_NAMES,Simulator

ASSETS=Path(os.environ.get('TROLLFX_FACTORY_PACKAGES_DIR',str(Path.home()/'asr10-force-assets-v1'))).expanduser()
SDK=sdk_path(os.environ.get('AKAI_FORCE_SDK'))

def _new_vst_bridge():
 plugin,host=build(SDK)
 return VSTBridge(host,plugin,ASSETS)

def _deterministic_noise(frames,seed=0x5eed5510,amplitude=.12):
 def f32(x): return struct.unpack('<f',struct.pack('<f',x))[0]
 result=[]
 for n in range(frames):
  if n>=round(48000*.5): result.extend((0.0,0.0));continue
  row=[]
  for lane in (1,2):
   x=(seed+n*2+lane)&0xffffffff
   x^=(x<<13)&0xffffffff;x&=0xffffffff;x^=x>>17;x&=0xffffffff;x^=(x<<5)&0xffffffff;x&=0xffffffff
   x=f32(f32(f32(x&0xffffff)/f32(8388607.5))-1.0)
   row.append(f32(x*f32(amplitude)))
  result.extend(row)
 return result

def _reference_input_sha(samples):
 return hashlib.sha256(struct.pack('<'+'f'*len(samples),*samples)).hexdigest()

def _expected_hall_startup_writes():
 row=next(x for x in (ASSETS/'provider-index.tsv').read_text().splitlines()[1:] if x.split('\t',1)[0]=='1')
 schedule=ASSETS/row.split('\t')[12]
 with schedule.open(newline='') as src:
  return [(int(x['relative_dsp_frame']),int(x['gpr'],16),int(x['value24'],16))
          for x in csv.DictReader(src)]

def _expected_hall_raw_group(raw):
 # Independent test-side transcription of the documented OS 3.53 conversion.
 coefficient=max(12,min(76,raw)); d2=coefficient<<8; d3=-d2
 d5=(d2*d3+0x3fffffff)>>7; gpr3=(d2<<8)&0xffffff
 tag=8 if raw<=119 else 127-raw
 return [(0x6e,raw<<16),(0x5b,(tag<<16)|raw),(0x03,gpr3),
         (0x04,(-gpr3)&0xffffff),(0x05,d5&0xffffff)]

def _mpcp_parameter_ids(chunk):
 if chunk[:4]!=b'MPCP': raise AssertionError('VST chunk is not MPCP')
 count=struct.unpack_from('<I',chunk,8)[0];pos=12;identities=[]
 for _ in range(count):
  size=chunk[pos];pos+=1
  identities.append(chunk[pos:pos+size].decode());pos+=size+8
 return identities

def _expected_hall_display(raw):
 # Duplicated OS LCD buckets transcribed from the validated 128-state table.
 duplicate_codes=(2,6,11,16,20,25,29,34,38,43,47,52,57,61,66,70,75,80,84,89,93,98,102,107,111,116,121,125)
 return raw-sum(code<=raw for code in duplicate_codes)

def _hall_decay_raw_step(raw,direction):
 adjacent=raw+direction
 if _expected_hall_display(adjacent)==_expected_hall_display(raw):
  return raw+2*direction
 return adjacent

def _write_pcm32_stereo(path,samples,rate=48000):
 with wave.open(str(path),'wb') as wf:
  wf.setnchannels(2);wf.setsampwidth(4);wf.setframerate(rate)
  vals=[max(-2147483648,min(2147483647,round(max(-1.0,min(1.0,x))*2147483648))) for x in samples]
  wf.writeframes(struct.pack('<'+'i'*len(vals),*vals))

def _export_actual_vst_pair(name,stimulus,values,raw_codes,outputs,register_rows,rate=48000):
 from audio_lab import analyze_bundle
 base=Path.home()/'.cache/trollfx-asr10-force-simulator/reports/actual-vst-audio-lab'
 base.mkdir(parents=True,exist_ok=True)
 wav_paths=[]
 for label,samples in zip(('a','b'),outputs):
  path=base/f'{name}-{label}.wav';_write_pcm32_stereo(path,samples,rate);wav_paths.append(path)
 commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=HERE.parents[1],text=True).strip()
 def row(index):
  frame,registers=register_rows[index]
  return {'display_value':values[index],'raw_code':raw_codes[index],
   'raw_code_basis':'original_os_observation','dsp_status':'applied','runtime_status':'ready',
   'firmware_status':'initialized','processing_rate_hz':48000.0,
   'package_provenance':'validated_factory_checkpoint','provenance_id':'ROM01-HALL-RUN-a7c4196b',
   'source_commit':commit,'register_updates':[{'frame':frame,'register':f'0x{gpr:02X}'} for gpr in registers]}
 metadata={'source':'actual_vst_audio','variation':1,'stimulus':stimulus,'case_id':name,
  'a':row(0),'b':row(1)}
 meta_path=base/f'{name}-metadata.json';meta_path.write_text(json.dumps(metadata,indent=2)+'\n')
 bundle_path=base/f'{name}.json'
 packer=HERE/'audio_lab_pack.py'
 subprocess.run([sys.executable,str(packer),'--metadata',str(meta_path),'--a-wav',str(wav_paths[0]),
  '--b-wav',str(wav_paths[1]),'--output',str(bundle_path)],check=True,capture_output=True,text=True)
 bundle=json.loads(bundle_path.read_text())
 checked=analyze_bundle(bundle)
 if checked['source']!='actual_vst_audio' or len(checked['cases'])!=1:
  raise AssertionError('VST2 output failed the existing AUDIO LAB artifact contract')
 return {'bundle':str(bundle_path),'wav_paths':[str(p) for p in wav_paths],
  'sha256':hashlib.sha256(bundle_path.read_bytes()).hexdigest(),
  'a_metrics':checked['cases'][0]['a']['metrics'],'b_metrics':checked['cases'][0]['b']['metrics']}

@unittest.skipUnless((ASSETS/'provider-index.tsv').is_file(),'private validated package root absent')
class NativePluginIntegration(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
  p,h=build(SDK)
  cls.v=VSTBridge(h,p,ASSETS)
 @classmethod
 def tearDownClass(cls): cls.v.close()
 def select(self,slot):
  self.v.set(0,(slot-1)/49)
  for _ in range(50):
   self.v.pump(256)
   if f'{slot:02}' in self.v.text(0) and 'READY' in self.v.text(0): break
  self.assertIn('READY',self.v.text(0),f'{slot} failed package load: {self.v.text(0)}')
 def test_fx_slot_host_parameter_selects_all_50_catalog_effects(self):
  vst=_new_vst_bridge()
  try:
   self.assertEqual(vst.num_params,64)
   self.assertEqual(vst.text(0,name=True),'FX Slot')
   for slot,name in enumerate(EFFECT_NAMES,start=1):
    vst.set(0,(slot-1)/49.0)
    self.assertAlmostEqual(vst.get(0),(slot-1)/49.0,places=5)
    for _ in range(100):
     vst.pump(256)
     display=vst.text(0)
     if display.endswith('/ READY'):
      break
    self.assertEqual(display,f'{slot:02d} {name} / READY',f'catalog slot {slot} did not load: {display}')
  finally:vst.close()
 def group(self,slot,param):
  # Firmware writes own the DSP through frame 12,983 (HALL) or each other
  # effect's validated terminal event. Make the edit only after that schedule.
  status=self.v.runtime_status()
  self.v.pump(max(0,status['initialization_complete_frame']-status['dsp_frames'])+2)
  self.v.reset_trace(); self.v.set(param,.83); self.v.pump(256)
  rows=self.v.trace_since(0)
  expected=ROUTES[slot][param-46][2]
  for i in range(len(rows)-len(expected)+1):
   g=rows[i:i+len(expected)]
   if [x['gpr'] for x in g]==expected and len({x['dsp_frame'] for x in g})==1: return g
  return []
 def test_layout_reads_real_generated_files(self):
  m=load_skin(SKIN)
  self.assertEqual([p['name'] for p in m['pages']],['BROWSE','EDIT','MIX'])
  self.assertEqual([p['width'] for p in m['pages']],[1280]*3)
  self.assertEqual(len(EFFECT_NAMES),50)
  self.assertEqual(m['pages'][1]['qlinks']['1'],46)
  self.assertEqual(m['pages'][1]['qlinks']['8'],53)
  self.select(1);values={i:self.v.get(i) for i in range(self.v.num_params)}
  report=layout_report(m,values,self.v.text,lambda i:self.v.text(i,True))
  self.assertFalse(any(w['issue']=='text clipped by widget bounds' for w in report['warnings']),report['warnings'])
  self.assertFalse(any(w['issue'] in ('overlapping label widget bounds','label overlaps control widget bounds') for w in report['warnings']),report['warnings'])
 def test_hall_room_pitch_and_return_route_to_dsp(self):
  cases=[(1,29,'DECAY TIME'),(3,46,'DECAY TIME'),(3,47,'DIFFUSION'),(39,46,'QUALITY'),(1,29,'DECAY TIME')]
  report=[]
  for slot,p,name in cases:
   self.select(slot); rows=self.group(slot,p)
   shown=self.v.text(p)
   ok=bool(rows) and name in shown
   report.append({'effect':slot,'vst_parameter':p,'display':shown,'gpr_group':rows,'passed':ok})
   self.assertTrue(ok,f'{slot} param {p} did not route: {shown}, trace={rows}')
  out=Path.home()/'.cache/trollfx-asr10-force-simulator/reports/native-sequence.json'
  out.parent.mkdir(parents=True,exist_ok=True);out.write_text(__import__('json').dumps(report,indent=2)+'\n')
 def test_hall_edit_slot3_keeps_legacy_identity_and_mirrors_index29(self):
  # Parameter 48 retains its EDIT SLOT 3 identity/index for saved chunks and
  # the other effect routes. On HALL, that hidden slot addresses the same
  # decay control as stable index 29, so V1.1 keeps it as a mirror and rejects
  # duplicate HALL writes. A legacy HALL Q3 automation lane is not an
  # independent route; preserving its ID does not claim playback compatibility.
  vst=_new_vst_bridge()
  try:
   self.assertEqual(vst.num_params,64)
   ids=_mpcp_parameter_ids(vst.save_state())
   self.assertEqual(ids[29],'factory_v4_slot1_decay_time')
   self.assertEqual(ids[48],'factory_edit_slot_3')
   self.assertEqual(vst.text(48,name=True),'EDIT SLOT 3')
   vst.pump(12985)
   startup=vst.runtime_status()
   self.assertEqual((startup['hall_raw_code'],startup['hall_display_value']),(52,40))
   self.assertEqual(vst.text(29),'40')
   self.assertAlmostEqual(vst.get(29),40/99.0,places=6)
   self.assertAlmostEqual(vst.get(48),40/99.0,places=6)
   self.assertEqual(vst.text(48),'DECAY TIME 0-99: 40')

   vst.reset_trace()
   vst.set(48,1.0)
   self.assertAlmostEqual(vst.get(48),40/99.0,places=6)
   self.assertAlmostEqual(vst.get(29),40/99.0,places=6)
   self.assertEqual(vst.text(48),'DECAY TIME 0-99: 40')
   vst.pump(256)
   unchanged=vst.runtime_status()
   self.assertEqual((unchanged['hall_raw_code'],unchanged['hall_display_value']),(52,40))
   self.assertEqual(vst.trace_since(0),[])

   vst.set(29,41/99.0)
   for _ in range(128):
    vst.pump(1)
    status=vst.runtime_status()
    if status['hall_decay_write_generation'] and status['hall_decay_write_applied_generation']==status['hall_decay_write_generation']:
     break
   status=vst.runtime_status()
   self.assertEqual((status['hall_raw_code'],status['hall_display_value']),(53,41))
   self.assertEqual(vst.text(29),'41')
   self.assertAlmostEqual(vst.get(29),41/99.0,places=6)
   self.assertAlmostEqual(vst.get(48),41/99.0,places=6)
   self.assertEqual(vst.text(48),'DECAY TIME 0-99: 41')
   saved=vst.save_state()
   self.assertEqual(_mpcp_parameter_ids(saved),ids)

   reloaded=_new_vst_bridge()
   try:
    reloaded.restore_state(saved)
    reloaded.pump(12985)
    for _ in range(128):
     status=reloaded.runtime_status()
     if status['hall_decay_write_generation'] and status['hall_decay_write_applied_generation']==status['hall_decay_write_generation']:
      break
     reloaded.pump(1)
    status=reloaded.runtime_status()
    self.assertEqual((status['hall_raw_code'],status['hall_display_value']),(53,41))
    self.assertEqual(reloaded.text(29),'41')
    self.assertEqual(reloaded.text(48),'DECAY TIME 0-99: 41')
    self.assertAlmostEqual(reloaded.get(48),41/99.0,places=6)
    self.assertEqual(_mpcp_parameter_ids(reloaded.save_state()),ids)
   finally:reloaded.close()
  finally:vst.close()
 def test_unmapped_effect_control_does_not_claim_verified_write(self):
  slot=10;self.select(slot);self.v.reset_trace();self.v.set(46,.91);self.v.pump(256)
  self.assertIn('NO VERIFIED CONTROL',self.v.text(46))
  self.assertIsNone(ROUTES.get(slot))
 def test_codex1_runtime_ready_flag_is_not_a_native_vst_route(self):
  sim=Simulator(ASSETS)
  try:
   sim.set_param(0,0,page='BROWSE');trace=sim.host.trace_latest()
   control=next(c for c in sim.model['factory_effects'][0]['controls'] if c['id']=='low_freq_decay_1')
   self.assertTrue(control['v05_runtime_ready']);self.assertIsNone(control['route'])
   event=sim.set_control('low_freq_decay_1',6)['event']
   self.assertFalse(event['dsp_sent']);self.assertEqual(event['runtime_state'],'PENDING_HOST_ROUTE')
   self.assertEqual(event['dsp_register_writes_applied'],[])
   self.assertEqual(sim.host.trace_latest(),trace)
  finally:sim.close()
 def test_state_save_restore_preserves_effect_and_control(self):
  self.select(1);self.v.set(29,41/99.0);self.v.pump(256);saved=self.v.save_state(); expected_canonical=self.v.get(29)
  self.select(3);self.v.pump(512);self.v.restore_state(saved);self.v.pump(512)
  self.assertIn('HALL REVERB',self.v.text(0));self.assertAlmostEqual(self.v.get(29),expected_canonical,places=3)
 def test_audio_callback_is_finite_and_effect_output_differs_from_bypass(self):
  n=4096;data=[];x=0x2468ace1
  for i in range(n):
   x=(1664525*x+1013904223)&0xffffffff; l=((x>>8)/8388608)-1
   x=(1664525*x+1013904223)&0xffffffff; r=((x>>8)/8388608)-1
   data.extend((l*.08,r*.08))
  for slot in (1,3):
   self.select(slot);self.v.set(4,1);dry=self.v.process(data,n,128)
   self.v.set(4,0);wet=self.v.process(data,n,128)
   self.assertTrue(all(math.isfinite(y) for y in wet+dry),f'effect {slot} non-finite')
   self.assertGreater(sum(abs(a-b) for a,b in zip(wet,dry))/len(wet),1e-5,f'effect {slot} has no wet/bypass difference')
 def test_hall_decay_register_route_is_not_yet_audible_and_unsupported_values_stay_pending(self):
  def render_at(value):
   sim=Simulator(ASSETS)
   sim.set_param(0,0,page='BROWSE')
   sim.select_variation(1) # PC Variation 1 context; provider manifest does not establish native variation metadata.
   event=sim.set_control('decay_time_1',value)['event']
   n=65536; audio=[]
   for i in range(n):
    left=.12*math.sin(2*math.pi*431*i/48000)+.03*math.sin(2*math.pi*997*i/48000)
    right=.11*math.sin(2*math.pi*563*i/48000)+.02*math.sin(2*math.pi*1301*i/48000)
    audio.extend((left,right))
   output=sim.host.process(audio,n,256)
   return sim,event,output
  a,e40,out40=render_at(40)
  b,e41,out41=render_at(41)
  try:
   self.assertEqual(e40['selected_effect']['slot'],1);self.assertEqual(e41['selected_variation'],1)
   self.assertTrue(e40['dsp_sent'] and e41['dsp_sent'])
   gprs=[int(x['gpr'],16) for x in e41['dsp_register_writes_applied']]
   register_orders=([3,4,5,0x5b,0x6e],[0x6e,0x5b,3,4,5])
   self.assertTrue(any(gprs[i:i+5] in register_orders for i in range(len(gprs)-4)),gprs)
   self.assertTrue(all(math.isfinite(x) for x in out40+out41))
   rms=math.sqrt(sum((x-y)**2 for x,y in zip(out40,out41))/len(out40))
   self.assertGreater(rms,1e-8,'HALL 40/41 must differ through actual VST2 processReplacing output')
   trace=b.host.trace_latest()
   unsupported=b.set_control('decay_time_1',99)['event']
   self.assertFalse(unsupported['dsp_sent'])
   self.assertEqual(unsupported['dsp_register_writes_applied'],[])
   self.assertEqual(b.host.trace_latest(),trace)
  finally:a.close();b.close()

 def test_vst2_hall_startup_defers_40_41_and_changes_processReplacing_audio(self):
  n=32768;stimulus=_deterministic_noise(n)
  results=[]
  expected_values={40:{3:0x340000,4:0xcc0000,5:0x6adfff,0x5b:0x080034,0x6e:0x340000},
                   41:{3:0x350000,4:0xcb0000,5:0x6a0dff,0x5b:0x080035,0x6e:0x350000}}
  # The verified host route uses its captured canonical state for display 40
  # (raw 52); the independent OS stepping experiment uses the lower raw 51
  # representation for an Up-selected display-40 comparison.
  for value,norm in ((40,0.0),(41,1.0)):
   vst=_new_vst_bridge()
   try:
    self.assertIn('DECAY TIME',vst.text(29,name=True))
    before=vst.runtime_status()
    self.assertEqual(before['firmware_writes_pending'],213)
    self.assertEqual(before['initialization_complete_frame'],12984)
    vst.reset_trace();vst.pump(12985)
    initialized=vst.runtime_status()
    self.assertEqual(initialized['initialization_complete'],1)
    self.assertEqual(initialized['firmware_writes_pending'],0)
    self.assertEqual(initialized['dsp_frames'],12985)
    vst.set(29,norm/99.0)
    audio=vst.process([0.0,0.0],1,1)+vst.process(stimulus,n,128)
    self.assertTrue(all(math.isfinite(x) for x in audio))
    status=vst.runtime_status()
    self.assertEqual(status['dsp_frames'],12986+n)
    self.assertEqual(status['initialization_complete'],1)
    self.assertEqual(status['firmware_writes_pending'],0)
    self.assertEqual(status['parameter_writes_pending'],0)
    self.assertEqual(status['last_parameter_write_applied'],1)
    rows=vst.trace_since(0)
    self.assertEqual(len([x for x in rows if x['dsp_frame']<12984]),213)
    self.assertEqual([(x['dsp_frame'],x['gpr'],x['value24']) for x in rows[:213]],_expected_hall_startup_writes())
    target=None
    for i in range(len(rows)-4):
     group=rows[i:i+5]
     if [x['gpr'] for x in group]==[3,4,5,0x5b,0x6e] and len({x['dsp_frame'] for x in group})==1:
      if {x['gpr']:x['value24'] for x in group}==expected_values[value]:target=group;break
    self.assertIsNotNone(target,f'VST2 register group for decay {value} not applied: {rows[-10:]}')
    self.assertEqual(target[0]['dsp_frame'],12985)
    results.append({'value':value,'audio':audio,'trace':target})
   finally:vst.close()
  diff=math.sqrt(sum((x-y)**2 for x,y in zip(results[0]['audio'],results[1]['audio']))/len(results[0]['audio']))
  self.assertGreater(diff,1e-8)
  exported=_export_actual_vst_pair('vst2_hall_40_vs_41_noise','noise',[40,41],[52,53],
   [results[0]['audio'],results[1]['audio']],
   [(results[i]['trace'][0]['dsp_frame'],[x['gpr'] for x in results[i]['trace']]) for i in range(2)])
  self.assertEqual(exported['a_metrics']['stereo']['rms']>0,True)

 def test_vst2_parameter_edit_during_startup_waits_for_terminal_firmware_event(self):
  vst=_new_vst_bridge()
  try:
   before=vst.runtime_status()
   self.assertEqual(before['firmware_writes_pending'],213)
   self.assertEqual(before['initialization_complete_frame'],12984)
   vst.reset_trace();vst.set(29,41/99.0)  # DECAY 41 through production index 29
   vst.pump(12984)                  # executes DSP frames 0..12983
   waiting=vst.runtime_status()
   self.assertEqual(waiting['dsp_frames'],12984)
   self.assertEqual(waiting['firmware_writes_pending'],0)
   self.assertEqual(waiting['initialization_complete'],1)
   self.assertEqual(waiting['hall_state_provenance'],1,
    'startup completed with the original raw state confirmed while the edit group remains queued')
   self.assertGreater(waiting['parameter_writes_pending'],0)
   self.assertEqual(waiting['last_parameter_write_applied'],0)
   self.assertEqual(len([r for r in vst.trace_since(0) if r['dsp_frame']<12984]),213)
   startup_rows=vst.trace_since(0)[:213]
   self.assertEqual([(r['dsp_frame'],r['gpr'],r['value24']) for r in startup_rows],_expected_hall_startup_writes())
   vst.pump(1)                     # non-HALL parameter groups apply at frame 12,984
   settled=vst.runtime_status()
   self.assertEqual(settled['dsp_frames'],12985)
   self.assertEqual(settled['parameter_writes_pending'],0)
   self.assertEqual(settled['last_parameter_write_applied'],1)
   self.assertEqual(settled['hall_decay_write_generation'],0)
   vst.pump(1)                     # HALL group follows once those writes have drained
   applied=vst.runtime_status()
   self.assertEqual(applied['dsp_frames'],12986)
   self.assertEqual(applied['parameter_writes_pending'],0)
   self.assertEqual(applied['last_parameter_write_applied'],1)
   self.assertEqual(applied['hall_state_provenance'],3)
   self.assertGreater(applied['hall_decay_write_generation'],0)
   self.assertEqual(applied['hall_decay_write_applied_generation'],applied['hall_decay_write_generation'])
   expected=_expected_hall_raw_group(53)
   rows=vst.trace_since(0);group=None
   for i in range(len(rows)-4):
    candidate=rows[i:i+5]
    if [(r['gpr'],r['value24']) for r in candidate]==expected:
     group=candidate;break
   self.assertIsNotNone(group,rows[-10:])
   self.assertEqual(group[0]['dsp_frame'],12985)
  finally:vst.close()

 def test_vst2_hall_editor_state_resolves_and_steps_raw_51_52(self):
  vst=_new_vst_bridge()
  try:
   before=vst.runtime_status()
   self.assertEqual(before['hall_state_provenance'],0)
   self.assertEqual(before['hall_display_value'],-1)
   vst.pump(12984)  # authenticated schedule ends at frame 12,983
   startup=vst.runtime_status()
   self.assertEqual(startup['initialization_complete'],1)
   self.assertEqual(startup['factory_variation'],1)
   self.assertEqual(startup['hall_state_provenance'],1)
   self.assertEqual((startup['hall_raw_code'],startup['hall_display_value']),(52,40))
   # Two unrelated verified BUS controls are queued for first safe frame;
   # they do not affect the five-GPR decay state match.
   self.assertEqual(startup['parameter_writes_pending'],2)
   # The OS step routine skips duplicate LCD buckets. At raw 52 / display 40,
   # Down skips raw 51 and reaches raw 50 / display 39; Up returns to raw 52.
   self.assertEqual(vst.test_step_hall_decay(-1),1)  # adapter accepted; group pending
   pending=vst.runtime_status()
   self.assertEqual((pending['hall_raw_code'],pending['hall_display_value']),(50,39))
   self.assertGreater(pending['parameter_writes_pending'],0)
   self.assertGreater(pending['hall_decay_write_generation'],pending['hall_decay_write_applied_generation'])
   pending_generation=pending['hall_decay_write_generation']
   vst.pump(1)
   down=vst.runtime_status()
   self.assertEqual((down['hall_raw_code'],down['hall_display_value']),(50,39))
   self.assertEqual(down['hall_state_provenance'],2)
   self.assertEqual(down['parameter_writes_pending'],0)
   self.assertEqual(down['hall_decay_write_applied_generation'],pending_generation)
   self.assertEqual(vst.test_step_hall_decay(1),1)
   vst.pump(1)
   up=vst.runtime_status()
   self.assertEqual((up['hall_raw_code'],up['hall_display_value']),(51,40))
   self.assertEqual(up['hall_state_provenance'],2)
   self.assertEqual(up['parameter_writes_pending'],0)
   self.assertEqual(vst.test_step_hall_decay(1),1)
   vst.pump(1)
   next_up=vst.runtime_status()
   self.assertEqual((next_up['hall_raw_code'],next_up['hall_display_value']),(53,41))
   self.assertEqual(next_up['hall_state_provenance'],2)
   self.assertEqual(vst.test_step_hall_decay(0),3)  # unsupported direction rejected
   self.assertEqual(vst.test_step_hall_decay(1,variation=2),3)  # unverified Variation 2 fails closed
   self.assertEqual((vst.runtime_status()['hall_raw_code'],vst.runtime_status()['hall_display_value']),(53,41))
  finally:vst.close()

 def test_vst2_index29_production_full_display_range_and_exact_acknowledgement(self):
  vst=_new_vst_bridge()
  try:
   self.assertEqual(vst.num_params,64)
   self.assertIn('DECAY TIME',vst.text(29,name=True))
   vst.pump(12985)
   startup=vst.runtime_status()
   self.assertEqual((startup['hall_raw_code'],startup['hall_display_value']),(52,40))
   self.assertEqual(startup['parameter_writes_pending'],0)
   raw=52
   current_display=_expected_hall_display(raw)
   outputs=[]
   stimulus=_deterministic_noise(48000,seed=0x5510dec)
   for display in range(100):
    direction=1 if display>current_display else -1
    path=[]
    while current_display!=display:
     raw=_hall_decay_raw_step(raw,direction)
     current_display=_expected_hall_display(raw)
     path.append(raw)
    before=vst.runtime_status()
    trace_cursor=vst.trace_latest()
    vst.set(29,display/99.0)  # real VST2 setParameter callback on stable index 29
    vst.pump(1)
    accepted=vst.runtime_status()
    if path:
     generation=accepted['hall_decay_write_generation']
     self.assertGreater(generation,before['hall_decay_write_generation'],display)
     for _ in range(128):
      status=vst.runtime_status()
      if status['hall_decay_write_applied_generation']>=generation: break
      vst.pump(1)
     status=vst.runtime_status()
     self.assertEqual(status['hall_decay_write_applied_generation'],generation,display)
     self.assertEqual(status['parameter_writes_pending'],0,display)
     self.assertEqual((status['hall_raw_code'],status['hall_display_value']),
                      (raw,display),display)
     rows=vst.trace_since(trace_cursor)
     expected=[]
     for selected_raw in path: expected.extend(_expected_hall_raw_group(selected_raw))
     self.assertEqual([(row['gpr'],row['value24']) for row in rows],expected,display)
     frame_groups=[rows[i:i+5] for i in range(0,len(rows),5)]
     self.assertTrue(all(len(group)==5 and len({row['dsp_frame'] for row in group})==1
                         for group in frame_groups),display)
     self.assertEqual([group[0]['dsp_frame'] for group in frame_groups],
                      list(range(frame_groups[0][0]['dsp_frame'],frame_groups[0][0]['dsp_frame']+len(path))),display)
    else:
     status=vst.runtime_status()
     self.assertEqual((status['hall_raw_code'],status['hall_display_value']),(raw,display))
     self.assertEqual(status['hall_decay_write_generation'],before['hall_decay_write_generation'])
    self.assertEqual(vst.text(29),str(display))

   # Render each acoustic checkpoint from an independently initialized plugin
   # so prior raw-step history cannot affect the comparison.
   for display in (0,50,99):
    audio_vst=_new_vst_bridge()
    try:
     audio_vst.pump(12985)
     audio_vst.set(29,display/99.0)
     generation=audio_vst.runtime_status()['hall_decay_write_generation']
     for _ in range(128):
      if audio_vst.runtime_status()['hall_decay_write_applied_generation']==generation: break
      audio_vst.pump(1)
     self.assertEqual(audio_vst.runtime_status()['hall_decay_write_applied_generation'],generation)
     audio=audio_vst.process(stimulus,48000,256)
     self.assertTrue(all(math.isfinite(x) for x in audio))
     self.assertGreater(sum(x*x for x in audio),1e-7)
     outputs.append(audio)
    finally: audio_vst.close()
   self.assertEqual(len(outputs),3)
   self.assertGreater(math.sqrt(sum((a-b)**2 for a,b in zip(outputs[0],outputs[1]))/len(outputs[0])),1e-7)
   self.assertGreater(math.sqrt(sum((a-b)**2 for a,b in zip(outputs[1],outputs[2]))/len(outputs[1])),1e-7)
  finally:vst.close()

 def test_vst2_legacy_mpcp_v2_hall_chunk_migrates_through_effSetChunk(self):
  fixtures=Path(__file__).resolve().parents[3]/'force_plugin/tests/fixtures'
  for legacy_value,expected_display,expected_raw in ((0,40,52),(1,41,53)):
   fixture=fixtures/f'hall_decay_legacy_v2_{legacy_value}.chunk'
   chunk=fixture.read_bytes()
   self.assertEqual(chunk[:4],b'MPCP')
   self.assertEqual(struct.unpack_from('<I',chunk,4)[0],2)
   vst=_new_vst_bridge()
   try:
    self.assertEqual(vst.num_params,64)
    current_ids=_mpcp_parameter_ids(vst.save_state())
    self.assertEqual(_mpcp_parameter_ids(chunk),current_ids)
    self.assertEqual(current_ids[29],'factory_v4_slot1_decay_time')
    vst.restore_state(chunk) # public VST2 effSetChunk path invokes SDK migration hook
    vst.pump(12985)
    for _ in range(128):
     status=vst.runtime_status()
     if status['hall_decay_write_generation'] and status['hall_decay_write_applied_generation']==status['hall_decay_write_generation']: break
     vst.pump(1)
    status=vst.runtime_status()
    self.assertGreater(status['hall_decay_write_generation'],0)
    self.assertEqual(status['hall_decay_write_applied_generation'],status['hall_decay_write_generation'])
    self.assertEqual((status['hall_display_value'],status['hall_raw_code']),
                     (expected_display,expected_raw))
    self.assertEqual(vst.text(29),str(expected_display))
    rows=vst.trace_since(0)
    self.assertTrue(any([(row['gpr'],row['value24']) for row in rows[i:i+5]]==_expected_hall_raw_group(expected_raw)
                        and len({row['dsp_frame'] for row in rows[i:i+5]})==1
                        for i in range(len(rows)-4)))
   finally:vst.close()

 def test_vst2_unknown_hdc_extension_is_ignored_without_corrupting_parameter_state(self):
  source=_new_vst_bridge()
  try:
   source.pump(12985)
   source.set(29,41/99.0)
   generation=source.runtime_status()['hall_decay_write_generation']
   for _ in range(128):
    if source.runtime_status()['hall_decay_write_applied_generation']==generation: break
    source.pump(1)
   self.assertEqual(source.runtime_status()['hall_decay_write_applied_generation'],generation)
   chunk=bytearray(source.save_state())
  finally: source.close()
  n=struct.unpack_from('<I',chunk,8)[0];pos=12;record29=None
  for _ in range(n):
   size=chunk[pos];pos+=1
   ident=bytes(chunk[pos:pos+size]).decode();pos+=size
   if ident=='factory_v4_slot1_decay_time': record29=(pos,pos+4)
   pos+=8
  self.assertEqual(n,64);self.assertIsNotNone(record29)
  extra_len=struct.unpack_from('<I',chunk,pos)[0]
  self.assertEqual(extra_len,7)
  valid_chunk=bytearray(chunk)
  chunk[record29[0]:record29[0]+4]=struct.pack('<f',40.0)
  chunk[record29[1]:record29[1]+4]=struct.pack('<f',40/99.0)
  chunk[pos+8]=2 # unknown HDC extension version; its raw=53 must not override param value 40
  restored=_new_vst_bridge()
  try:
   restored.restore_state(bytes(chunk));restored.pump(12985)
   status=restored.runtime_status()
   self.assertEqual((status['hall_display_value'],status['hall_raw_code']),(40,52))
   self.assertEqual(restored.text(29),'40')
  finally: restored.close()

  # An HDC1 v1 extension marks this as a new-format chunk even when its
  # parameter record happens to contain the old plain/norm 1/1 signature.
  valid_chunk[record29[0]:record29[0]+4]=struct.pack('<f',1.0)
  valid_chunk[record29[1]:record29[1]+4]=struct.pack('<f',1.0)
  valid_chunk[pos+9]=2 # full-range-used, raw state absent
  valid_chunk[pos+10]=0
  restored=_new_vst_bridge()
  try:
   restored.restore_state(bytes(valid_chunk));restored.pump(12985)
   for _ in range(128):
    status=restored.runtime_status()
    if status['hall_decay_write_generation'] and status['hall_decay_write_applied_generation']==status['hall_decay_write_generation']: break
    restored.pump(1)
   status=restored.runtime_status()
   self.assertEqual((status['hall_display_value'],status['hall_raw_code']),(1,2))
   self.assertEqual(restored.text(29),'1') # plain value remains 1; no legacy migration to display 41
  finally: restored.close()

 def test_vst2_queued_hall_parameter_chunk_prefers_saved_display_over_stale_raw(self):
  source=_new_vst_bridge()
  try:
   source.pump(12985)
   before=source.runtime_status()
   self.assertEqual((before['hall_raw_code'],before['hall_display_value']),(52,40))
   source.set(29,41/99.0)  # Queue the production index29 edit without processing it.
   chunk=source.save_state() # getChunk runs while applied DSP raw remains 52.
   self.assertEqual(source.runtime_status()['hall_raw_code'],52)
   self.assertEqual(chunk[-7:-3],b'HDC1')
   self.assertEqual(chunk[-1],52)
  finally: source.close()

  restored=_new_vst_bridge()
  try:
   restored.restore_state(chunk)
   restored.pump(12985)
   for _ in range(128):
    status=restored.runtime_status()
    if status['hall_decay_write_generation'] and status['hall_decay_write_applied_generation']==status['hall_decay_write_generation']: break
    restored.pump(1)
   status=restored.runtime_status()
   self.assertGreater(status['hall_decay_write_generation'],0)
   self.assertEqual(status['hall_decay_write_applied_generation'],status['hall_decay_write_generation'])
   self.assertEqual((status['hall_display_value'],status['hall_raw_code']),(41,53))
   self.assertEqual(restored.text(29),'41')
  finally: restored.close()

 def test_vst2_hall_all_128_raw_states_and_original_os_directional_steps(self):
  vst=_new_vst_bridge()
  try:
   vst.reset_trace();vst.pump(12985)
   startup=vst.runtime_status()
   self.assertEqual((startup['hall_raw_code'],startup['hall_display_value']),(52,40))
   self.assertEqual(startup['hall_state_provenance'],1)
   cursor=vst.trace_latest()
   for raw in range(128):
    self.assertEqual(vst.test_set_hall_raw_state(raw,1),1,f'raw state {raw} rejected')
    generation=vst.runtime_status()['hall_decay_write_generation']
    for _ in range(16):
     status=vst.runtime_status()
     if status['hall_decay_write_applied_generation']==generation: break
     vst.pump(1)
    status=vst.runtime_status()
    self.assertEqual(status['hall_decay_write_applied_generation'],generation,raw)
    self.assertEqual(status['hall_raw_code'],raw)
    self.assertEqual(status['hall_display_value'],_expected_hall_display(raw))
    rows=vst.trace_since(cursor);cursor=vst.trace_latest()
    self.assertEqual([(r['gpr'],r['value24']) for r in rows],_expected_hall_raw_group(raw),raw)
    self.assertEqual(len({r['dsp_frame'] for r in rows}),1,raw)
    chunk=vst.save_state()
    restored=_new_vst_bridge()
    try:
     restored.restore_state(chunk)  # ordinary VST2 effSetChunk path
     restored.pump(12985)
     for _ in range(16):
      restored_status=restored.runtime_status()
      if restored_status['hall_decay_write_generation'] and restored_status['hall_decay_write_applied_generation']==restored_status['hall_decay_write_generation']: break
      restored.pump(1)
     restored_status=restored.runtime_status()
     self.assertGreater(restored_status['hall_decay_write_generation'],0,raw)
     self.assertEqual(restored_status['hall_decay_write_applied_generation'],
                      restored_status['hall_decay_write_generation'],raw)
     self.assertEqual((restored_status['hall_raw_code'],restored_status['hall_display_value']),
                      (raw,_expected_hall_display(raw)),raw)
     self.assertEqual(restored.text(29),str(_expected_hall_display(raw)),raw)
     cursor=restored.trace_latest() # traced SDK writes are shared across simulator instances
    finally: restored.close()
   self.assertEqual(vst.test_set_hall_raw_state(128,1),3)
   self.assertEqual(vst.test_set_hall_raw_state(40,2),3)
   # Return to the observed V1 startup group, then use the original OS step
   # API: Down skips raw 51; Up from 50 reaches 51, then Up skips raw 52.
   self.assertEqual(vst.test_set_hall_raw_state(52,1),1);vst.pump(2)
   self.assertEqual(vst.test_step_hall_decay(-1,1),1);vst.pump(2)
   self.assertEqual((vst.runtime_status()['hall_raw_code'],vst.runtime_status()['hall_display_value']),(50,39))
   self.assertEqual(vst.test_step_hall_decay(+1,1),1);vst.pump(2)
   self.assertEqual((vst.runtime_status()['hall_raw_code'],vst.runtime_status()['hall_display_value']),(51,40))
   self.assertEqual(vst.test_step_hall_decay(+1,1),1);vst.pump(2)
   self.assertEqual((vst.runtime_status()['hall_raw_code'],vst.runtime_status()['hall_display_value']),(53,41))
  finally:vst.close()

 def test_vst2_hfd_existing_31_32_points_production_route_audio_and_chunk(self):
  input_audio=_deterministic_noise(131072,seed=0xA51010)
  expected_writes={31:[(0x6c,0x57ffff),(0x6d,0x280000)],
                   32:[(0x6c,0x56ffff),(0x6d,0x290000)]}
  outputs={}
  for display,norm in ((31,0.0),(32,1.0)):
   vst=_new_vst_bridge()
   try:
    self.assertEqual(vst.num_params,64)
    self.assertEqual(vst.text(1),'100%')
    self.assertEqual(vst.text(2),'0.0 dB')
    self.assertEqual(vst.text(3),'0.0 dB')
    ids=_mpcp_parameter_ids(vst.save_state())
    self.assertEqual(ids[30],'factory_v4_slot1_hi_freq_damping')
    self.assertIn('HI FREQ DAMPING',vst.text(30,name=True))
    vst.pump(12985)
    self.assertEqual(vst.text(30),'31')
    before=vst.runtime_status()['parameter_write_generation']
    cursor=vst.trace_latest()
    vst.set(30,norm)  # Production VST2 effSetParameter, preserving choice 31/32.
    vst.pump(1)
    queued=vst.runtime_status()
    generation=queued['parameter_write_generation']
    self.assertGreater(generation,before)
    for _ in range(128):
     if vst.runtime_status()['parameter_write_applied_generation']==generation: break
     vst.pump(1)
    status=vst.runtime_status()
    self.assertEqual(status['parameter_write_applied_generation'],generation)
    self.assertEqual(vst.text(30),str(display))
    self.assertAlmostEqual(vst.get(30),norm,places=5)
    rows=vst.trace_since(cursor);target=None
    for i in range(len(rows)-1):
     candidate=rows[i:i+2]
     if [(x['gpr'],x['value24']) for x in candidate]==expected_writes[display]:
      target=candidate;break
    self.assertIsNotNone(target,display)
    self.assertEqual(len({x['dsp_frame'] for x in target}),1)
    if display==31:
     repeat_cursor=vst.trace_latest()
     repeat_status=vst.runtime_status()
     vst.pump(128)
     settled=vst.runtime_status()
     self.assertEqual(settled['parameter_write_generation'],repeat_status['parameter_write_generation'])
     self.assertEqual(settled['parameter_write_applied_generation'],generation)
     self.assertFalse(any(x['gpr'] in (0x6c,0x6d) for x in vst.trace_since(repeat_cursor)))

    saved=vst.save_state()
    restored=_new_vst_bridge()
    try:
     self.assertEqual(_mpcp_parameter_ids(saved),ids)
     restore_cursor=restored.trace_latest()
     restored.restore_state(saved)
     restored.pump(12985)
     for _ in range(128):
      restore_status=restored.runtime_status()
      if restore_status['parameter_write_generation'] and restore_status['parameter_write_applied_generation']==restore_status['parameter_write_generation']: break
      restored.pump(1)
     restore_status=restored.runtime_status()
     self.assertGreater(restore_status['parameter_write_generation'],0)
     self.assertEqual(restore_status['parameter_write_applied_generation'],
                      restore_status['parameter_write_generation'])
     self.assertEqual(restored.text(30),str(display))
     self.assertAlmostEqual(restored.get(30),norm,places=5)
     restored_rows=restored.trace_since(restore_cursor);restored_pair=None
     for i in range(len(restored_rows)-1):
      candidate=restored_rows[i:i+2]
      if [(x['gpr'],x['value24']) for x in candidate]==expected_writes[display]:
       restored_pair=candidate;break
     self.assertIsNotNone(restored_pair,('chunk restore',display))
     self.assertEqual(len({x['dsp_frame'] for x in restored_pair}),1)
     outputs[display]=restored.process(input_audio,len(input_audio)//2,256)
    finally: restored.close()
   finally: vst.close()

  no_edit=_new_vst_bridge()
  try:
   no_edit.pump(12985)
   self.assertEqual(no_edit.text(30),'31')
   generation=no_edit.runtime_status()['parameter_write_generation']
   cursor=no_edit.trace_latest()
   no_edit.pump(128)
   idle=no_edit.runtime_status()
   self.assertEqual(idle['parameter_write_generation'],generation)
   idle_rows=no_edit.trace_since(cursor)
   self.assertFalse(any(x['gpr'] in (0x6c,0x6d) for x in idle_rows))
   outputs[0]=no_edit.process(input_audio,len(input_audio)//2,256)
   self.assertGreater(sum(x*x for x in outputs[0]),1e-7)
  finally: no_edit.close()

  self.assertTrue(all(math.isfinite(x) for out in outputs.values() for x in out))
  self.assertGreater(sum(x*x for x in outputs[31]),1e-7)
  different_point_rms=math.sqrt(sum((a-b)**2 for a,b in zip(outputs[31],outputs[32]))/len(outputs[31]))
  self.assertGreater(different_point_rms,1e-8)

 def test_hall_touch_visibility_flags_hide_duplicate_decay_and_unmapped_slots(self):
  vst=_new_vst_bridge()
  try:
   self.assertEqual(vst.num_params,64)
   self.assertEqual([vst.text(index,name=True) for index in range(55,64)],
                    ['SLOT 1 ON','SLOT 2 ON','SLOT 3 ON','SLOT 4 ON',
                     'SLOT 5 ON','SLOT 6 ON','SLOT 7 ON','SLOT 8 ON','BANK SELECT ON'])
   # HALL slot 3 mirrors direct decay index29 and rejects duplicate writes;
   # slot 4 is the verified two-choice HFD path, and empty slots stay hidden.
   expected=[1,1,0,1,0,0,0,0,0]
   self.assertEqual([round(vst.get(index)) for index in range(55,64)],expected)
   vst.set(0,0.0)  # HALL
   vst.set(54,0.0) # first and only edit bank
   vst.pump(1)
   self.assertEqual([round(vst.get(index)) for index in range(55,64)],expected)
   # ROOM has three verified dynamic slots, so the availability gates expose
   # exactly those; the selector remains hidden because this effect has one bank.
   vst.set(0,2.0/49.0)
   vst.pump(1)
   self.assertEqual([round(vst.get(index)) for index in range(55,64)],
                    [1,1,1,0,0,0,0,0,0])
   self.assertEqual(round(vst.get(63)),0)
  finally:vst.close()

 def test_vst2_fixed_edit_slot4_formats_and_routes_hall_hfd(self):
  input_audio=_deterministic_noise(131072,seed=0x49A510)
  expected={31:[(0x6c,0x57ffff),(0x6d,0x280000)],
            32:[(0x6c,0x56ffff),(0x6d,0x290000)]}
  outputs={}
  for display,norm in ((31,0.0),(32,1.0)):
   vst=_new_vst_bridge()
   try:
    self.assertEqual(vst.num_params,64)
    ids=_mpcp_parameter_ids(vst.save_state())
    self.assertEqual(ids[49],'factory_edit_slot_4')
    self.assertEqual(vst.text(49,name=True),'EDIT SLOT 4')
    self.assertEqual(vst.text(49),'HI FREQ DAMPING 31/32:31')
    vst.pump(12985)
    slot_text=vst.text(0)
    self.assertIn('01 HALL REVERB / READY',slot_text)
    self.assertLessEqual(len(slot_text),31)
    cursor=vst.trace_latest()
    before=vst.runtime_status()['parameter_write_generation']
    vst.set(49,norm)
    vst.pump(1)
    generation=vst.runtime_status()['parameter_write_generation']
    self.assertGreater(generation,before)
    for _ in range(128):
     if vst.runtime_status()['parameter_write_applied_generation']==generation: break
     vst.pump(1)
    status=vst.runtime_status()
    self.assertEqual(status['parameter_write_applied_generation'],generation)
    self.assertEqual(vst.text(49),f'HI FREQ DAMPING 31/32:{display}')
    self.assertEqual(vst.get(49),norm)
    rows=vst.trace_since(cursor);matched=None
    for i in range(len(rows)-1):
     group=rows[i:i+2]
     if [(x['gpr'],x['value24']) for x in group]==expected[display]:
      matched=group;break
    self.assertIsNotNone(matched,('EDIT SLOT 4 route',display))
    self.assertEqual(len({x['dsp_frame'] for x in matched}),1)
    outputs[display]=vst.process(input_audio,len(input_audio)//2,256)
   finally:vst.close()
  delta=math.sqrt(sum((a-b)**2 for a,b in zip(outputs[31],outputs[32]))/len(outputs[31]))
  self.assertGreater(delta,1e-8)

 def test_vst2_unmapped_edit_slot4_is_display_only_and_rejects_changes(self):
  vst=_new_vst_bridge()
  try:
   vst.set(0,(10-1)/49)
   for _ in range(50):
    vst.pump(256)
    if '10' in vst.text(0) and 'READY' in vst.text(0): break
   self.assertIn('READY',vst.text(0),vst.text(0))
   self.assertIn('NO VERIFIED CONTROL',vst.text(49))
   status=vst.runtime_status()
   vst.pump(max(0,status['initialization_complete_frame']-status['dsp_frames'])+2)
   for _ in range(128):
    status=vst.runtime_status()
    if status['firmware_writes_pending']==0 and status['parameter_writes_pending']==0: break
    vst.pump(1)
   status=vst.runtime_status()
   self.assertEqual(status['firmware_writes_pending'],0)
   self.assertEqual(status['parameter_writes_pending'],0)
   before=vst.get(49)
   status_before=vst.runtime_status()
   cursor=vst.trace_latest()
   vst.set(49,1.0)
   self.assertEqual(vst.get(49),before)
   vst.pump(128)
   status_after=vst.runtime_status()
   self.assertEqual(status_after['parameter_write_generation'],status_before['parameter_write_generation'])
   self.assertFalse(any(x['gpr'] in (0x6c,0x6d) for x in vst.trace_since(cursor)))
   self.assertIn('NO VERIFIED CONTROL',vst.text(49))
  finally:vst.close()

 def test_vst2_hall_full_range_actual_audio_lab_pair_10_vs_90(self):
  input_audio=_deterministic_noise(480000);outputs=[];register_rows=[]
  for display in (10,90):
   vst=_new_vst_bridge()
   try:
    self.assertEqual(vst.num_params,64)
    self.assertIn('DECAY TIME',vst.text(29,name=True))
    vst.pump(12985)
    self.assertEqual((vst.runtime_status()['hall_raw_code'],vst.runtime_status()['hall_display_value']),(52,40))
    generation_before=vst.runtime_status()['hall_decay_write_generation']
    vst.set(29,display/99.0)  # production VST2 effSetParameter index 29
    vst.pump(1)
    generation=vst.runtime_status()['hall_decay_write_generation']
    self.assertGreater(generation,generation_before)
    for _ in range(128):
     if vst.runtime_status()['hall_decay_write_applied_generation']==generation: break
     vst.pump(1)
    status=vst.runtime_status()
    self.assertEqual(status['hall_decay_write_applied_generation'],generation)
    raw=status['hall_raw_code']
    self.assertEqual((raw,status['hall_display_value']), (raw,display))
    rows=vst.trace_since(0);expected=_expected_hall_raw_group(raw);target=None
    for i in range(len(rows)-4):
     candidate=rows[i:i+5]
     if [(x['gpr'],x['value24']) for x in candidate]==expected: target=candidate;break
    self.assertIsNotNone(target,raw);self.assertEqual(len({x['dsp_frame'] for x in target}),1)
    outputs.append(vst.process(input_audio,480000,256))
    register_rows.append((target[0]['dsp_frame'],[x['gpr'] for x in target]))
   finally:vst.close()
  self.assertGreater(math.sqrt(sum((a-b)**2 for a,b in zip(*outputs))/len(outputs[0])),1e-6)
  for output in outputs:
   self.assertTrue(all(math.isfinite(x) for x in output))
   self.assertGreater(sum(x*x for x in output),1e-7)

 def test_vst2_raw_hall_extremes_match_codex3_standalone_measurements(self):
  bundle_dir=os.environ.get('TROLLFX_HALL_AUDIO_LAB_BUNDLE_DIR')
  qa_path=os.environ.get('TROLLFX_HALL_AUDIO_LAB_QA_REPORT')
  if not bundle_dir or not qa_path:self.skipTest('local Codex 3 HALL artifacts are not configured')
  qa=json.loads(Path(qa_path).read_text())
  if qa['validator']['bundle_analysis']!='PASS_FOR_ALL_FOUR_BUNDLES':self.fail('Codex 3 artifact validation was not PASS')
  measurement_rows=[c for group in qa['audio_lab_measurements'] for c in group['cases']]
  input_audio=_deterministic_noise(480000)
  self.assertEqual(_reference_input_sha(input_audio),qa['stimuli']['per_rate_sha256']['Experimental48000']['noise_burst'])
  pairs=((10,90,13,115),(0,99,0,127));measurements=[]
  def metrics(samples):
   return {'rms':math.sqrt(sum(x*x for x in samples)/len(samples)),
           'peak':max(abs(x) for x in samples)}
  for left_display,right_display,left_raw,right_raw in pairs:
   outputs=[];trace_groups=[]
   for raw in (left_raw,right_raw):
    vst=_new_vst_bridge()
    try:
     self.assertTrue(vst.enable_test_raw_override())
     vst.reset_trace();vst.pump(12985) # finish the authentic 213-event schedule with silence
     initialized=vst.runtime_status()
     self.assertEqual(initialized['initialization_complete'],1)
     self.assertEqual(initialized['firmware_writes_pending'],0)
     self.assertEqual(initialized['writes_applied'],213)
     self.assertTrue(vst.set_test_hall_raw(raw))
     vst.process([0.0,0.0],1,1)       # commit the five-register OS group at the current DSP frame
     applied=vst.runtime_status()
     self.assertEqual(applied['parameter_writes_pending'],0)
     self.assertEqual(applied['last_parameter_write_applied'],1)
     rows=vst.trace_since(0);target=None
     self.assertEqual([(r['dsp_frame'],r['gpr'],r['value24']) for r in rows[:213]],_expected_hall_startup_writes())
     expected_order=[0x6e,0x5b,0x03,0x04,0x05]
     for i in range(len(rows)-4):
      group=rows[i:i+5]
      if [r['gpr'] for r in group]==expected_order and len({r['dsp_frame'] for r in group})==1 and group[0]['value24']==raw<<16:
       target=group;break
     self.assertIsNotNone(target,f'OS raw group {raw} missing from VST2 trace')
     self.assertEqual(target[0]['dsp_frame'],12985)
     audio=vst.process(input_audio,480000,256)
     self.assertTrue(all(math.isfinite(x) for x in audio))
     outputs.append(audio)
     trace_groups.append((target[0]['dsp_frame'],[r['gpr'] for r in target]))
    finally:vst.close()
   actual_a,actual_b=metrics(outputs[0]),metrics(outputs[1])
   diff=[a-b for a,b in zip(outputs[0],outputs[1])]
   actual_diff=metrics(diff)
   expected=next(c for c in measurement_rows if c['display_values']==[left_display,right_display]
                 and c['stimulus']=='noise' and c['processing_rates_hz']==[48000,48000])
   # The VST backend applies no normalization, runs wet=100%, input/output at
   # 0 dB, and has the same two-frame runtime latency. The desktop plugin's
   # 5 ms effect-switch fade is completed during the 0.27 s firmware settle.
   for got,want in zip((actual_a['rms'],actual_b['rms']),expected['rms']):
    self.assertLess(abs(got-want),max(2e-5,want*.02),(got,want))
   self.assertLess(abs(actual_diff['rms']-expected['difference_rms']),max(2e-5,expected['difference_rms']*.02),
                   (actual_diff['rms'],expected['difference_rms']))
   self.assertLess(abs(actual_diff['peak']-expected['difference_peak']),.005,
                   (actual_diff['peak'],expected['difference_peak']))
   name=f'vst2_hall_{left_display}_vs_{right_display}_noise'
   artifact=_export_actual_vst_pair(name,'noise',[left_display,right_display],[left_raw,right_raw],outputs,trace_groups)
   measurements.append({'case':name,'display':[left_display,right_display],'raw':[left_raw,right_raw],
    'actual_rms':[actual_a['rms'],actual_b['rms']],'reference_rms':expected['rms'],
    'actual_difference_rms':actual_diff['rms'],'reference_difference_rms':expected['difference_rms'],
    'actual_difference_peak':actual_diff['peak'],'reference_difference_peak':expected['difference_peak'],
    'artifact':artifact})
  report=Path.home()/'.cache/trollfx-asr10-force-simulator/reports/vst2-hall-reference-reconciliation.json'
  report.parent.mkdir(parents=True,exist_ok=True)
  report.write_text(json.dumps({'source':'actual_vst_audio','reference_source':'standalone_experimental_runtime',
   'processing_rate_hz':48000,'host_rate_hz':48000,'wet':1.0,'input_gain_db':0.0,'output_gain_db':0.0,
   'normalization':'none','dry_latency_frames':2,'plugin_switch_fade_frames':240,
   'cases':measurements},indent=2)+'\n')

 def test_vst2_nonfinite_parameter_and_audio_inputs_are_sanitized(self):
  vst=_new_vst_bridge()
  try:
   for index in range(vst.num_params):
    vst.set(index,.375)
    prior=vst.get(index)
    for value in (float('nan'),float('inf'),float('-inf')):
     vst.set(index,value)
     self.assertEqual(vst.get(index),prior,
      f'non-finite setParameter for index {index} must be rejected without mutation')
   n=4096;inputs=[]
   for i in range(n):
    if i%4==0:inputs.extend((float('nan'),float('inf')))
    elif i%4==1:inputs.extend((float('-inf'),.25))
    elif i%4==2:inputs.extend((.5,float('nan')))
    else:inputs.extend((0.0,-.25))
   output=vst.process(inputs,n,128)
   self.assertTrue(all(math.isfinite(x) for x in output))
  finally:vst.close()

 def test_vst2_rapid_repeated_hall_edits_preserve_latest_value(self):
  vst=_new_vst_bridge()
  try:
   vst.reset_trace()
   for value in (0.0,1.0,0.0,1.0):vst.set(29,value)
   self.assertEqual(vst.runtime_status()['parameter_writes_pending'],0,
                    'parameter callbacks only update the host value; DSP work waits for process')
   self.assertEqual(vst.text(29),'99')
   self.assertEqual(vst.text(48),'DECAY TIME 0-99: 99')
   self.assertAlmostEqual(vst.get(48),vst.get(29),places=6)
   vst.pump(12985)
   initialized=vst.runtime_status()
   self.assertEqual(initialized['initialization_complete'],1)
   self.assertEqual(initialized['parameter_writes_pending'],0)
   self.assertEqual(initialized['last_parameter_write_applied'],1)
   self.assertEqual((initialized['hall_raw_code'],initialized['hall_display_value']),(52,40))
   vst.reset_trace()
   # Rapid callbacks before processing collapse to the latest host value.
   # Once accepted, the complete OS-derived path is queued one five-GPR group
   # per DSP frame; a new callback during that path becomes the next target.
   vst.set(29,0.0);vst.set(29,1.0)
   vst.process([0.0,0.0],1,1)
   first=vst.runtime_status();first_generation=first['hall_decay_write_generation']
   self.assertGreater(first_generation,0)
   self.assertEqual(first['parameter_writes_pending'],290) # 58 remaining groups × five GPRs
   self.assertEqual(first['hall_decay_write_applied_generation'],0)
   self.assertEqual((first['hall_raw_code'],first['hall_display_value']),(127,99))
   pending_depth=[first['parameter_writes_pending']]
   # This later set must win, but must not splice into or duplicate the
   # already queued original step path.
   for value in (0.0,1.0,0.0):vst.set(29,value)
   self.assertEqual(vst.text(29),'0')
   self.assertEqual(vst.text(48),'DECAY TIME 0-99: 0')
   self.assertAlmostEqual(vst.get(48),vst.get(29),places=6)
   drained_first_frames=0
   while vst.runtime_status()['hall_decay_write_applied_generation']!=first_generation:
    vst.pump(1);drained_first_frames+=1
    pending_depth.append(vst.runtime_status()['parameter_writes_pending'])
    self.assertLess(drained_first_frames,1000)
   self.assertEqual(drained_first_frames,58)
   self.assertEqual(vst.runtime_status()['parameter_writes_pending'],0)
   self.assertEqual(pending_depth,[290-5*i for i in range(59)])

   # The first process after generation 1 drains schedules only the latest
   # display target (zero), then acknowledges it after its own final group.
   vst.process([0.0,0.0],1,1)
   second=vst.runtime_status();second_generation=second['hall_decay_write_generation']
   self.assertGreater(second_generation,first_generation)
   self.assertEqual(second['parameter_writes_pending'],490) # 98 remaining groups × five GPRs
   pending_depth_2=[second['parameter_writes_pending']]
   drained_second_frames=0
   while vst.runtime_status()['hall_decay_write_applied_generation']!=second_generation:
    vst.pump(1);drained_second_frames+=1
    pending_depth_2.append(vst.runtime_status()['parameter_writes_pending'])
    self.assertLess(drained_second_frames,1000)
   self.assertEqual(drained_second_frames,98)
   self.assertEqual(pending_depth_2,[490-5*i for i in range(99)])
   status=vst.runtime_status()
   self.assertEqual(status['parameter_writes_pending'],0)
   self.assertEqual(status['hall_decay_write_applied_generation'],second_generation)
   self.assertEqual((status['hall_raw_code'],status['hall_display_value']),(0,0))
   self.assertEqual(vst.text(29),'0')
   self.assertEqual(vst.text(48),'DECAY TIME 0-99: 0')
   self.assertAlmostEqual(vst.get(48),vst.get(29),places=6)

   # Full trace equals the two accepted raw paths. This catches a duplicate
   # hidden index-48 route, a dropped group, or a group applied out of order.
   rows=vst.trace_since(0)
   groups=[]
   for i in range(0,len(rows),5):
    g=rows[i:i+5]
    self.assertEqual(len(g),5,rows[-12:])
    self.assertEqual([r['gpr'] for r in g],[0x6e,0x5b,0x03,0x04,0x05])
    self.assertEqual(len({r['dsp_frame'] for r in g}),1)
    groups.append(g)
   raw=52;first_path=[]
   while _expected_hall_display(raw)!=99:
    raw=_hall_decay_raw_step(raw,1);first_path.append(raw)
   raw=127;second_path=[]
   while _expected_hall_display(raw)!=0:
    raw=_hall_decay_raw_step(raw,-1);second_path.append(raw)
   expected=[write for code in first_path+second_path for write in _expected_hall_raw_group(code)]
   actual=[(row['gpr'],row['value24']) for group in groups for row in group]
   self.assertEqual(actual,expected)
   self.assertEqual(len(first_path),59)
   self.assertEqual(len(second_path),99)
   trace_after=vst.trace_latest()
   vst.pump(10000)
   stable=vst.runtime_status()
   self.assertEqual(stable['parameter_writes_pending'],0)
   self.assertEqual(stable['hall_decay_write_generation'],second_generation)
   self.assertEqual(stable['hall_decay_write_applied_generation'],second_generation)
   self.assertEqual(vst.trace_latest(),trace_after)
  finally:vst.close()
 def test_hall_native_runtime_adapter_real_api_both_gate_states(self):
  root=HERE.parents[1]
  source=root/'tools/force_simulator/tests/test_hall_decay_native_adapter.cpp'
  with tempfile.TemporaryDirectory(prefix='trollfx-hall-native-') as tmp:
   for gate in (0,1):
    binary=Path(tmp)/f'hall-adapter-gate-{gate}'
    command=['g++','-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-DTROLLFX_SIMULATOR_TRACE',
      f'-DTROLLFX_HALL_DECAY_NATIVE_GATE={gate}','-I'+str(root/'include'),'-I'+str(root/'src'),str(source),
      str(root/'src/es5510_factory_runtime.cpp'),str(root/'src/es5510.cpp'),str(root/'src/hall_decay_native_adapter.cpp'),'-pthread','-o',str(binary)]
    subprocess.run(command,check=True,cwd=root,capture_output=True,text=True)
    result=subprocess.run([str(binary)],check=True,cwd=root,capture_output=True,text=True)
    self.assertIn('HALL native adapter tests: PASS',result.stdout)
 def test_wav_endpoint_builds_wet_and_bypass_pcm_outputs(self):
  buf=io.BytesIO(); vals=[]
  for i in range(2048):
   x=9000 if i==0 else int(3000*math.sin(i*.071));vals.extend((x,-x))
  with wave.open(buf,'wb') as w:w.setnchannels(2);w.setsampwidth(2);w.setframerate(48000);w.writeframes(struct.pack('<'+'h'*len(vals),*vals))
  sim=Simulator(ASSETS)
  try:
   sim.set_param(0,0,page='BROWSE');res=sim.process_wav(buf.getvalue(),128)
   self.assertEqual(res['frames'],2048);self.assertEqual(res['sample_rate_hz'],48000)
   self.assertNotEqual(res['wet_sha256'],res['bypass_sha256'])
   self.assertTrue(res['wet_wav_base64'] and res['bypass_wav_base64'])
  finally:sim.close()

 def test_pc_variation_drafts_are_independent_and_unsupported_undo_reset_do_not_write(self):
  sim=Simulator(ASSETS)
  try:
   sim.set_param(0,0,page='BROWSE')
   sim.select_variation(2)
   trace_before=sim.host.trace_latest()
   exact_in_pc_variation=sim.set_control('decay_time_1',41)['event']
   self.assertFalse(exact_in_pc_variation['dsp_sent'])
   self.assertEqual(exact_in_pc_variation['runtime_state'],'PC_ONLY_VARIATION')
   self.assertEqual(sim.host.trace_latest(),trace_before)
   first=sim.set_control('decay_time_1',42)['event']
   self.assertFalse(first['dsp_sent'])
   sim.select_variation(3)
   sim.set_control('decay_time_1',43)
   sim.select_variation(2)
   self.assertEqual(next(c['value'] for c in sim.state()['inspector_controls'] if c['id']=='decay_time_1'),42)
   sim.undo_draft()
   self.assertEqual(next(c['value'] for c in sim.state()['inspector_controls'] if c['id']=='decay_time_1'),41)
   sim.set_control('decay_time_1',45)
   result=sim.reset_draft()
   self.assertFalse(result['event']['dsp_sent'])
   self.assertEqual(result['event']['dsp_register_writes_applied'],[])
   self.assertEqual(next(c['value'] for c in result['state']['inspector_controls'] if c['id']=='decay_time_1'),40)
  finally: sim.close()

 def test_pc_draft_schema_migrates_stable_id_without_changing_vst_state(self):
  first=Simulator(ASSETS);second=Simulator(ASSETS)
  try:
   first.set_param(0,0,page='BROWSE');first.select_variation(2);first.set_control('decay_time_1',47)
   document=first.export_pc_drafts()
   self.assertEqual(document['schema_version'],1)
   # Version 0 was the prior unversioned slot:variation draft dictionary.
   legacy={'schema_version':0,'drafts':{**document['drafts'],'1:2':{**document['drafts']['1:2'],'removed_manual_widget':9}}}
   second.set_param(0,0,page='BROWSE')
   trace_before=second.host.trace_since(0)
   result=second.import_pc_drafts(legacy)
   self.assertGreaterEqual(result['drafts_restored'],1);self.assertFalse(result['dsp_sent'])
   self.assertEqual(result['orphaned'][0]['control_id'],'removed_manual_widget')
   self.assertEqual(result['orphaned'][0]['value'],9)
   second.select_variation(2)
   control=next(c for c in second.state()['inspector_controls'] if c['id']=='decay_time_1')
   self.assertEqual(control['value'],47)
   self.assertEqual(control['canonical_identity'],'ASR10:ROM-01:decay_time_1')
   self.assertEqual(second.host.get(29),first.host.get(29))
   self.assertEqual(second.host.trace_since(0),trace_before)
  finally:first.close();second.close()

 def test_unresolved_envelope_components_do_not_accept_pc_edits(self):
  sim=Simulator(ASSETS)
  try:
   sim.set_param(0,21/49,page='BROWSE')
   with self.assertRaisesRegex(ValueError,'not part of the selected effect'):
    sim.set_control('manual_env_lev_6',60)
   effect=sim.model['factory_effects'][21]
   self.assertTrue(any('five values' in x for x in effect['manual_group_warnings']))
   self.assertEqual(effect['os_scan_status'],'complete')
  finally:sim.close()

 def test_original_os_monitor_proxy_is_local_and_read_only(self):
  requests=[]
  class Handler(http.server.BaseHTTPRequestHandler):
   def log_message(self,*args):pass
   def do_GET(self):
    requests.append(('GET',self.path))
    if self.path=='/api/status':payload={'selected_slot':4,'selected_name':'DUAL DELAYS','variation':1,'parameter':'BS1 TIME R','display_value':'700','lcd':'DUAL DELAYS BS1 TIME R 700','recovery_status':'PARTIAL','register_count':2}
    else:payload={'events':[{'id':1,'type':'gpr','gpr':'0x0C','value':'0x520900','frame':12,'pc':'0xFFF0'}]}
    raw=json.dumps(payload).encode();self.send_response(200);self.send_header('Content-Type','application/json');self.send_header('Content-Length',str(len(raw)));self.end_headers();self.wfile.write(raw)
   def do_POST(self):requests.append(('POST',self.path));self.send_error(405)
  upstream=http.server.ThreadingHTTPServer(('127.0.0.1',0),Handler)
  thread=threading.Thread(target=upstream.serve_forever,daemon=True);thread.start()
  old=os.environ.get('TROLLFX_OS_MONITOR_URL');os.environ['TROLLFX_OS_MONITOR_URL']=f'http://127.0.0.1:{upstream.server_port}'
  sim=Simulator(ASSETS)
  try:
   data=sim.os_monitor_snapshot()
   self.assertTrue(data['connected']);self.assertEqual(data['selected_slot'],4)
   self.assertEqual(data['register_writes'][0]['gpr'],'0x0C')
   self.assertEqual([x[0] for x in requests],['GET','GET'])
   with self.assertRaisesRegex(ValueError,'localhost HTTP'):
    os.environ['TROLLFX_OS_MONITOR_URL']='https://example.com';Simulator.__new__(Simulator).__init__(ASSETS)
  finally:
   sim.close();upstream.shutdown();upstream.server_close();thread.join(timeout=1)
   if old is None:os.environ.pop('TROLLFX_OS_MONITOR_URL',None)
   else:os.environ['TROLLFX_OS_MONITOR_URL']=old

 def test_audit_event_logs_page_qlink_vst_canonical_and_dsp(self):
  sim=Simulator(ASSETS)
  try:
   status=sim.host.runtime_status()
   sim.host.pump(max(0,status['initialization_complete_frame']-status['dsp_frames'])+2)
   sim.select_page(1);event=sim.set_param(48,.9,page='EDIT',qlink=3)
   self.assertEqual(event['physical_equivalent_qlink'],3)
   self.assertEqual(event['vst_parameter_index'],48)
   self.assertEqual(event['resolved_canonical_control']['id'],'decay_time')
   self.assertTrue(event['matched_control_write_group'])
   self.assertTrue(sim.log_path.is_file())
   lines=sim.log_path.read_text().splitlines()
   self.assertEqual(json.loads(lines[0])['event_type'],'page_navigation')
   self.assertEqual(json.loads(lines[-1])['physical_equivalent_qlink'],3)
  finally:sim.close()

if __name__=='__main__': unittest.main(verbosity=2)
