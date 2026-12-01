"""Detector controls: byte mutations and incomplete traces must never pass."""
import sys,struct,tempfile,unittest,os,subprocess,time,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from gameplay_trace import compare
from audit_gameplay import run_driver_process_tree,run_proved,coverage,scenario_environment,fresh_scenario_root,replay_frames,replay_matches_trace,comparator_inputs,compare_saved_files
class TraceControls(unittest.TestCase):
 def setUp(self):
  self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup);self.root=Path(self.tmp.name)
  self.dims=(1,0x70,0x690,4,4);self.size=16+sum(self.dims[1:]);self.data=b'OR2LIVE1'+struct.pack('<5I',*self.dims)
  for i in range(3):self.data+=struct.pack('<4I',i,16,2,i)+bytes(self.size-16)
 def pair(self,a,b):
  x=self.root/'a';y=self.root/'b';x.write_bytes(a);y.write_bytes(b);return compare(x,y)
 def test_exact(self):self.assertEqual(self.pair(self.data,self.data)['status'],'passed')
 def test_each_component_mutation(self):
  for off,name in [(0,'metadata'),(16,'car'),(16+0x70,'physics_body'),(16+0x70+0x690,'history'),(self.size-1,'event_flags')]:
   d=bytearray(self.data);d[28+self.size+off]^=1;r=self.pair(self.data,d)
   self.assertEqual(r['status'],'different');self.assertEqual(r['mismatching_records'],1);self.assertEqual(r['first_divergence']['component'],name)
 def test_absent_tail_fails(self):self.assertEqual(self.pair(self.data,self.data[:-self.size])['status'],'different')
 def test_empty_truncated_bad_header(self):
  for d in [b'',self.data[:28],self.data[:-1],b'wrongtag'+self.data[8:],self.data[:8]+bytes(20)+self.data[28:]]:
   with self.assertRaises(ValueError):self.pair(d,d)
 def test_layout_mismatch(self):
  d=bytearray(self.data);struct.pack_into('<5I',d,8,1,0x6f,0x691,4,4)
  with self.assertRaises(ValueError):self.pair(self.data,d)
 def test_no_resynchronization(self):
  self.assertEqual(self.pair(self.data,self.data[:28]+self.data[28+self.size:])['status'],'different')
 def test_inactive_contact_payload_keeps_raw_difference(self):
  dims=(1,0x800,0x690,4,4);size=16+sum(dims[1:]);v=bytearray(b'OR2LIVE1'+struct.pack('<5I',*dims)+struct.pack('<4I',0,16,5,0)+bytes(size-16))
  struct.pack_into('<II',v,28+16+0x3a8,0,0xffffffff);w=bytearray(v);w[28+16+0x3b0]=7
  r=self.pair(v,w);self.assertEqual(r['status'],'different');self.assertEqual(r['mismatching_records'],1);self.assertEqual(r['inactive_contact_payload_bytes'],1);self.assertEqual(r['active_state_status'],'passed')
  for at,value in [(0x3a8,1),(0x3ac,2)]:
   a=bytearray(v);b=bytearray(w);struct.pack_into('<I',a,28+16+at,value);struct.pack_into('<I',b,28+16+at,value)
   self.assertEqual(self.pair(a,b)['active_state_status'],'different')
  w=bytearray(v);w[28+16+0x3a8]=1;self.assertEqual(self.pair(v,w)['active_state_status'],'different')
 def test_scenario_fixture_overrides_suite_and_audio_stays_muted(self):
  e=scenario_environment({'KEEP':'base','OR2_AUDIT_LICENSE':'base'},
                         {'OR2_AUDIT_LICENSE':'suite'},
                         {'OR2_AUDIT_LICENSE':'scenario','OR2_MUTE':'0','SDL_AUDIODRIVER':'real'})
  self.assertEqual(e['OR2_AUDIT_LICENSE'],'scenario');self.assertEqual(e['KEEP'],'base')
  self.assertEqual(e['OR2_MUTE'],'1');self.assertEqual(e['SDL_AUDIODRIVER'],'dummy')
 def test_both_executing_comparators_have_source_identities(self):
  identities=comparator_inputs()
  self.assertEqual({Path(p).name for p in identities},{'audit_gameplay.py','gameplay_trace.py'})
  self.assertTrue(all(len(h)==64 and Path(p).is_file() for p,h in identities.items()))
 def test_gameplay_runners_never_overwrite_existing_evidence(self):
  repo=Path(__file__).resolve().parents[1]
  suite=self.root/'suite.json'
  suite.write_text(json.dumps({'schema':1,'reference_scope':'test','scenarios':[{'name':'case','input':str(self.root/'missing'),'frames':1}]}))
  for script in ('audit_gameplay.py','audit_gameplay_continuous.py'):
   out=self.root/script;out.mkdir();report=out/'report.json';report.write_bytes(b'prior evidence')
   args=[sys.executable,str(repo/'tools'/script),'--suite',str(suite),'--out',str(out)]
   result=subprocess.run(args,capture_output=True,text=True)
   self.assertNotEqual(result.returncode,0)
   self.assertIn('output directory already exists',result.stderr)
   self.assertEqual(report.read_bytes(),b'prior evidence')
  fresh=self.root/'fresh'
  result=subprocess.run([sys.executable,str(repo/'tools'/'audit_gameplay.py'),'--suite',str(suite),'--out',str(fresh)],capture_output=True,text=True)
  self.assertEqual(result.returncode,2)
  self.assertEqual(json.loads((fresh/'report.json').read_text())['status'],'unverified')
 def test_campaigns_and_sides_have_fresh_user_directories(self):
  a=fresh_scenario_root(self.root,'0123456789abcdef','same-race','native')
  b=fresh_scenario_root(self.root,'fedcba9876543210','same-race','native')
  c=fresh_scenario_root(self.root,'0123456789abcdef','same-race','original')
  self.assertEqual(len({a,b,c}),3)
  a.mkdir();marker=a/'GHOST01.DAT';marker.write_bytes(b'previous saved ghost')
  with self.assertRaises(FileExistsError):fresh_scenario_root(self.root,'0123456789abcdef','same-race','native')
  self.assertEqual(marker.read_bytes(),b'previous saved ghost')
  for name in ('','../race','race/name'):
   with self.assertRaises(ValueError):fresh_scenario_root(self.root,'0123456789abcdef',name,'native')
 def test_pad_tape_length_cannot_silently_extend_requested_run(self):
  p=self.root/'pad';p.write_bytes(bytes(41*11))
  self.assertEqual(replay_frames(p),11)
  self.assertTrue(replay_matches_trace(p,10));self.assertTrue(replay_matches_trace(p,11))
  for frames in (0,True,5,9,12):self.assertFalse(replay_matches_trace(p,frames))
  p.write_bytes(bytes(42))
  with self.assertRaises(ValueError):replay_frames(p)
 def test_reference_identity_and_freshness(self):
  v={'has_game':True,'muted':True,'exit':3,'runtime_faults':{'clean':True},'execution_kind':'original_entries_on_native_services','status':'reference_run_completed','entries':[{'diverged':0,'original_errors':0,'gaps':0}]}
  self.assertTrue(run_proved(0,True,v,'original','original_entries_on_native_services'))
  self.assertFalse(run_proved(0,False,v,'original','original_entries_on_native_services'))
  self.assertFalse(run_proved(1,True,v,'original','original_entries_on_native_services'))
  self.assertFalse(run_proved(0,True,v,'native','original_entries_on_native_services'))
  for key,value in [('has_game',False),('muted',False),('exit',-11),('execution_kind','native_only'),('runtime_faults',{'clean':False})]:
   bad=dict(v);bad[key]=value;self.assertFalse(run_proved(0,True,bad,'original','original_entries_on_native_services'))
 def test_incomplete_reference_cannot_pass_with_equal_traces(self):
  good={'has_game':True,'muted':True,'exit':0,'runtime_faults':{'clean':True},'execution_kind':'original_entries_on_native_services','status':'reference_run_completed','entries':[{'diverged':0,'original_errors':0,'gaps':0}]}
  self.assertTrue(run_proved(0,True,good,'original','original_entries_on_native_services'))
  for status in ('issues_found','unverified',None):
   self.assertFalse(run_proved(0,True,{**good,'status':status},'original','original_entries_on_native_services'))
  for entries in ([],None,[{}],[{'diverged':0,'original_errors':1,'gaps':0}],[{'diverged':0,'original_errors':0,'gaps':1}],[{'diverged':1,'original_errors':0,'gaps':0}]):
   self.assertFalse(run_proved(0,True,{**good,'entries':entries},'original','original_entries_on_native_services'))
  native={**good,'execution_kind':'native_only','status':'native_run_completed','entries':[]}
  self.assertTrue(run_proved(0,True,native,'native','original_entries_on_native_services'))
 def test_saved_files_require_complete_exact_payloads(self):
  a=self.root/'native-save';b=self.root/'original-save';a.mkdir();b.mkdir()
  self.assertEqual(compare_saved_files(a,b,['GHOST01.DAT'])['status'],'unverified')
  (a/'GHOST01.DAT').write_bytes(b'NHOT'+bytes(100));(b/'GHOST01.DAT').write_bytes(b'NHOT'+bytes(100))
  self.assertEqual(compare_saved_files(a,b,['GHOST01.DAT'])['status'],'passed')
  (b/'GHOST01.DAT').write_bytes(b'NHOT'+bytes(99)+b'1')
  result=compare_saved_files(a,b);self.assertEqual(result['status'],'different');self.assertEqual(result['files'][0]['first_difference'],103)
  (b/'GHOST01.DAT').write_bytes(b'NHOT'+bytes(99))
  self.assertEqual(compare_saved_files(a,b)['status'],'different')
  (b/'GHOST01.DAT').unlink();self.assertEqual(compare_saved_files(a,b)['status'],'different')
 def test_saved_file_inventory_is_not_just_common_prefix(self):
  a=self.root/'native-save';b=self.root/'original-save';a.mkdir();b.mkdir()
  for p in (a,b):(p/'common.dat').write_bytes(b'same')
  self.assertEqual(compare_saved_files(a,b)['status'],'passed')
  (b/'extra.dat').write_bytes(b'extra');self.assertEqual(compare_saved_files(a,b)['status'],'different')
  self.assertEqual(compare_saved_files(a,self.root/'missing')['status'],'unverified')
 def test_ground_contacts_are_not_wall_proof(self):
  r=self.pair(self.data,self.data)
  self.assertIn('confirmed wall-controller passes',coverage(r,{'wall_contact_frames':1}))
  self.assertIn('race variant 5',coverage(r,{'variants':[5]}))
 def test_manager_state_and_real_checkpoint(self):
  dims=(2,0x70,0x690,4,4,0x3b0);stride=16+sum(dims[1:]);v=bytearray(b'OR2LIVE2'+struct.pack('<6I',*dims))
  for i in range(3):
   row=bytearray(struct.pack('<4I',i,16,1,i)+bytes(stride-16));struct.pack_into('<I',row,16+sum(dims[1:5])+0x300,int(i>0));v+=row
  r=self.pair(v,v);self.assertEqual(r['status'],'passed');self.assertEqual(len(r['native_checkpoints']),1);self.assertEqual(coverage(r,{'checkpoints':1,'minimum_race_records':1}),[])
  w=bytearray(v);w[32+stride+16+sum(dims[1:5])+0x2fc]^=1
  self.assertEqual(self.pair(v,w)['first_divergence']['component'],'race_manager')
 def test_contact_observation(self):
  d=bytearray(self.data);struct.pack_into('<I',d,28+self.size+16+0x70+0x68c,2)
  r=self.pair(d,d);self.assertEqual(r['native_contact_frames'],1);self.assertEqual(r['native_first_contact']['input'],1)
 def test_driver_deadline_stops_actual_grandchild(self):
  pidfile=self.root/'game.pid'
  worker="import os,sys,time;from pathlib import Path;Path(sys.argv[1]).write_text(str(os.getpid()));time.sleep(60)"
  driver="import subprocess,sys;subprocess.Popen([sys.executable,'-c',sys.argv[1],sys.argv[2]]).wait()"
  with (self.root/'driver.log').open('w') as out:
   with self.assertRaises(subprocess.TimeoutExpired):
    run_driver_process_tree([sys.executable,'-c',driver,worker,str(pidfile)],cwd=self.root,env=os.environ.copy(),stdout=out,timeout=2)
  self.assertTrue(pidfile.is_file(),'Deadline test did not actually create the game child')
  pid=int(pidfile.read_text())
  def running():
   if os.name=='posix' and Path('/proc').is_dir():
    try:return Path('/proc',str(pid),'stat').read_text().rsplit(')',1)[1].split()[0]!='Z'
    except FileNotFoundError:return False
   if os.name=='nt':
    import ctypes
    k=ctypes.WinDLL('kernel32',use_last_error=True);k.OpenProcess.restype=ctypes.c_void_p
    h=k.OpenProcess(0x100000,False,pid)
    if not h:return False
    k.WaitForSingleObject.argtypes=[ctypes.c_void_p,ctypes.c_uint32];k.CloseHandle.argtypes=[ctypes.c_void_p]
    alive=k.WaitForSingleObject(h,0)==258;k.CloseHandle(h);return alive
   try:os.kill(pid,0);return True
   except ProcessLookupError:return False
  try:
   deadline=time.monotonic()+2
   while running() and time.monotonic()<deadline:time.sleep(.01)
   self.assertFalse(running(),'A game process survived the driver timeout')
  finally:
   if running():os.kill(pid,9)
 def test_driver_success_waits_for_actual_child(self):
  marker=self.root/'child-completed'
  worker="import sys;from pathlib import Path;Path(sys.argv[1]).write_text('finished')"
  driver="import subprocess,sys;raise SystemExit(subprocess.call([sys.executable,'-c',sys.argv[1],sys.argv[2]]))"
  with (self.root/'success.log').open('w') as out:
   code=run_driver_process_tree([sys.executable,'-c',driver,worker,str(marker)],cwd=self.root,env=os.environ.copy(),stdout=out,timeout=10)
  self.assertEqual(code,0);self.assertEqual(marker.read_text(),'finished')
 def test_driver_failure_return_code_is_preserved(self):
  with (self.root/'failure.log').open('w') as out:
   code=run_driver_process_tree([sys.executable,'-c','raise SystemExit(7)'],cwd=self.root,env=os.environ.copy(),stdout=out,timeout=10)
  self.assertEqual(code,7)
 def test_driver_launch_error_is_not_completion(self):
  with (self.root/'missing.log').open('w') as out:
   with self.assertRaises(OSError):
    run_driver_process_tree([str(self.root/'absent-driver')],cwd=self.root,env=os.environ.copy(),stdout=out,timeout=1)
if __name__=='__main__':unittest.main()
