"""Run isolated native/reference gameplay pairs from the same recorded pad tape.

The manifest must describe reference boundaries explicitly. This tool never
claims a complete original executable comparison from an entry-level oracle.
It compares every retained byte without normalizing values or resynchronizing.
"""
from __future__ import annotations
import argparse,hashlib,json,os,re,signal,subprocess,sys,time,uuid
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor,as_completed
from gameplay_trace import compare

def digest(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def comparator_inputs():
 return {str(path):digest(path) for path in (Path(__file__).resolve(),Path(compare.__code__.co_filename).resolve())}

def run_driver_process_tree(command,*,cwd,env,stdout,timeout):
 # The driver starts a game of its own. Killing only that driver when the
 # outer deadline wins leaves the game alive and corrupts later measurements.
 # Keep this bounded invocation in its own group, never the caller's group.
 flags=subprocess.CREATE_NEW_PROCESS_GROUP if os.name=='nt' else 0
 with subprocess.Popen(command,cwd=cwd,env=env,stdout=stdout,stderr=subprocess.STDOUT,
                       start_new_session=os.name=='posix',creationflags=flags) as child:
  try:return child.wait(timeout=timeout)
  except BaseException:
   if os.name=='posix':
    try:os.killpg(child.pid,signal.SIGKILL)
    except ProcessLookupError:pass
   elif os.name=='nt':
    # The root is still retained by Popen while taskkill walks its children.
    try:subprocess.run(['taskkill','/F','/T','/PID',str(child.pid)],stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL,timeout=10,check=False)
    except (OSError,subprocess.TimeoutExpired):pass
   if child.poll() is None:child.kill()
   child.wait(timeout=10)
   raise

def fresh_scenario_root(root,run_id,name,side):
 # Round names repeat across campaigns. Each invocation needs a distinct
 # directory, including its saves/ghosts; timestamps alone are insufficient.
 if not re.fullmatch(r'[0-9a-f]{16}',run_id) or not re.fullmatch(r'[A-Za-z0-9_-]+',name) or side not in ('native','original'):
  raise ValueError('invalid gameplay run identity')
 path=Path(root)/('pair-'+run_id+'-'+name+'-'+side)
 if path.exists():raise FileExistsError('Refusing pre-existing gameplay state: '+str(path))
 return path

def replay_frames(path):
 # InputReplay::filter writes 41 bytes per sample, without a header. Its
 # final quit sample may precede the trace writer, giving one extra sample.
 size=Path(path).stat().st_size
 if not size or size%41:raise ValueError('empty or truncated pad replay')
 return size//41

def replay_matches_trace(path,frames):
 return isinstance(frames,int) and not isinstance(frames,bool) and frames>0 and replay_frames(path) in (frames,frames+1)

def run_proved(code,fresh,report,side,reference_kind):
 if not isinstance(report,dict):return False
 expected='native_only' if side=='native' else reference_kind
 status='native_run_completed' if side=='native' else 'reference_run_completed'
 entries=report.get('entries')
 if not isinstance(entries,list):return False
 if side=='original' and reference_kind=='original_entries_on_native_services' and not entries:return False
 if any(not isinstance(row,dict) or any(not isinstance(row.get(key),int) or isinstance(row.get(key),bool) or row[key]!=0
                                      for key in ('diverged','original_errors','gaps')) for row in entries):return False
 return (code==0 and fresh and report.get('has_game') is True and report.get('muted') is True
         and report.get('exit') in (0,3) and report.get('runtime_faults',{}).get('clean') is True
         and report.get('execution_kind')==expected and report.get('status')==status)

def compare_saved_files(native,original,required=()):
 # Complete persistent files are additional observed state. Matching driving
 # traces cannot certify a write that failed or stored different record bytes.
 roots=[Path(native),Path(original)]
 if not all(path.is_dir() for path in roots):
  return {'status':'unverified','reason':'Save directory missing','roots':[str(path) for path in roots]}
 inventories=[{str(path.relative_to(root)):path for path in root.rglob('*') if path.is_file()} for root in roots]
 names=sorted(inventories[0].keys()|inventories[1].keys());rows=[]
 for name in names:
  paths=[inventory.get(name) for inventory in inventories]
  values=[path.read_bytes() if path else None for path in paths]
  same=values[0] is not None and values[0]==values[1]
  row={'name':name,'equal':same,'paths':[str(path) if path else None for path in paths],
       'sizes':[len(value) if value is not None else None for value in values],
       'sha256':[hashlib.sha256(value).hexdigest() if value is not None else None for value in values]}
  if not same and all(value is not None for value in values):
   first=next((i for i,(x,y) in enumerate(zip(*values)) if x!=y),min(map(len,values)))
   row['first_difference']=first
  rows.append(row)
 missing=[name for name in required if any(name not in inventory for inventory in inventories)]
 return {'status':'different' if any(not row['equal'] for row in rows) else 'unverified' if missing else 'passed',
         'files':rows,'missing_required':missing,'scope':'Exact complete SaveGame files; no timestamp or payload normalization. Required filenames distinguish a real created save from two empty directories.'}

def scenario_environment(base,shared,specific):
 # Scenario fixtures override suite defaults; every application stays muted.
 return {**base,**shared,**specific,'OR2_MUTE':'1','SDL_AUDIODRIVER':'dummy','SDL_VIDEODRIVER':'dummy'}

def coverage(result,required):
 variants={r['variant'] for r in result['mode_variant_coverage'] if r['mode']==16 and r['records']>0}
 trail=[r['mode'] for r in result['native_mode_changes']]
 missing=[]
 if sum(r['records'] for r in result['mode_variant_coverage'] if r['mode']==16)<required.get('minimum_race_records',60):missing.append('sustained gameplay')
 for v in required.get('variants',[]):
  if v not in variants:missing.append('race variant '+str(v))
 for v in required.get('modes',[]):
  if v not in trail:missing.append('mode '+str(v))
 if len(result['native_course_changes'])-1<required.get('section_changes',0):missing.append('natural course section changes')
 if len(result.get('native_checkpoints',[]))<required.get('checkpoints',0):missing.append('confirmed stage-clear checkpoint')
 if result.get('native_wall_controller_passes',0)<required.get('wall_contact_frames',0):missing.append('confirmed wall-controller passes')
 if trail.count(30)<required.get('retries',0):missing.append('RETRY lifecycle')
 if trail.count(32)<required.get('frontend_entries',0):missing.append('return to frontend')
 return missing

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--suite',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--jobs',type=int,default=2);a=p.parse_args()
 if not 1<=a.jobs<=4:p.error('jobs must be 1..4')
 suite=json.loads(a.suite.read_text());root=a.suite.resolve().parent;o=a.out.resolve()
 try:o.mkdir(parents=True,exist_ok=False)
 except FileExistsError:p.error('output directory already exists; choose a fresh directory')
 if suite.get('schema')!=1 or not suite.get('scenarios') or not suite.get('reference_scope'):p.error('nonempty version-1 suite and explicit reference_scope required')
 names=[spec.get('name','') for spec in suite['scenarios']]
 if len(set(names))!=len(names) or any(not re.fullmatch(r'[A-Za-z0-9_-]+',name) for name in names):p.error('unique portable scenario names required')
 invalid=[]
 for spec in suite['scenarios']:
  try:
   if not replay_matches_trace(spec['input'],spec['frames']):invalid.append({'name':spec['name'],'trace_frames':spec['frames'],'pad_samples':replay_frames(spec['input'])})
  except (OSError,ValueError,KeyError) as ex:invalid.append({'name':spec['name'],'error':str(ex)})
 if invalid:
  (o/'report.json').write_text(json.dumps({'status':'unverified','whole_game_certified':False,'muted':True,'reason':'Replay does not match the complete requested run; record a separate tape for a shorter run.','invalid_inputs':invalid},indent=2)+'\n');return 2
 run_id=uuid.uuid4().hex[:16]
 tool_inputs=comparator_inputs()
 if suite.get('prepare'):
  with (o/'prepare.log').open('w') as f:prepared=subprocess.run(suite['prepare'],cwd=root,stdout=f,stderr=subprocess.STDOUT).returncode
  if prepared:
   (o/'report.json').write_text(json.dumps({'status':'unverified','reason':'Current-source preparation failed','prepare_exit':prepared})+'\n');return 2
 evidence_path=Path(suite['source_evidence']) if suite.get('source_evidence') else None
 evidence=json.loads(evidence_path.read_text()) if evidence_path else {}
 def stale_inputs():
  return [path for path,expected in evidence.get('files',{}).items() if not Path(path).is_file() or digest(path)!=expected]
 stale_before=stale_inputs()
 if stale_before:
  (o/'report.json').write_text(json.dumps({'status':'unverified','reason':'Stale source/build evidence','changed':stale_before})+'\n');return 2
 binary=Path(suite['binary']).resolve(strict=True);before=digest(binary);rows=[]
 if evidence and evidence.get('binary_sha256')!=before:
  (o/'report.json').write_text(json.dumps({'status':'unverified','reason':'Binary differs from prepared source evidence'})+'\n');return 2
 def one(spec):
  name=spec['name'];tape=Path(spec['input']).resolve(strict=True);tape_hash=digest(tape);runs={}
  for side in ('native','original'):
   try:game_root=fresh_scenario_root(suite['scenario_root'],run_id,name,side)
   except (ValueError,FileExistsError) as ex:
    result={'name':name,'status':'unverified','reason':str(ex),'runs':runs,'required':spec.get('required',{})}
    (o/(name+'.json')).write_text(json.dumps(result,indent=2)+'\n');return result
   tag=game_root.name
   env=scenario_environment(os.environ,suite.get('environment',{}),spec.get('environment',{}))
   env.update(AUDIT_TAG=tag,OR2_AUDIT_PLAY=str(tape),OR2_AUDIT_STATE='1',OR2_HOST_FRAMES=str(spec['frames']),OR2_LOCKSTEP='0' if side=='native' else '1')
   env.pop('OR2_AUDIT_RECORD',None);env.pop('OR2_AUDIT_AUTODRIVE',None);env.pop('OR2_LOCKSTEP_ORIGINAL',None)
   if side=='original':env['OR2_LOCKSTEP_ORIGINAL']='1'
   log=o/(name+'-'+side+'.log');start=time.time_ns()
   try:
    with log.open('w') as f:code=run_driver_process_tree(suite['driver'],cwd=root,env=env,stdout=f,timeout=spec.get('timeout',600))
   except (OSError,subprocess.TimeoutExpired) as ex:
    with log.open('a') as f:f.write('\nIncomplete execution: '+str(ex)+'\n')
    code=None
   report_path=game_root/'report.json';trace=game_root/'game/audit-state.bin'
   try:
    report=json.loads(report_path.read_text())
    fresh=min(report_path.stat().st_mtime_ns,trace.stat().st_mtime_ns)>=start
   except (OSError,ValueError):report={};fresh=False
   valid=run_proved(code,fresh,report,side,suite.get('reference_kind','original_entries_on_native_services'))
   runs[side]={'status':'completed' if valid else 'unverified','driver_exit':code,'report':str(report_path),'trace':str(trace),'log':str(log),'execution_kind':report.get('execution_kind'),'fresh_output':fresh,'started_ns':start}
  result={'name':name,'input_sha256':tape_hash,'runs':runs,'required':spec.get('required',{})}
  if not all(r['status']=='completed' for r in runs.values()):result.update(status='unverified',reason='A gameplay process did not complete with fresh, clean evidence')
  else:
   try:comp=compare(runs['native']['trace'],runs['original']['trace'])
   except (OSError,ValueError) as ex:result.update(status='unverified',reason=str(ex));comp=None
   if comp:
    collision_file=Path(runs['native']['trace']).with_name('audit-collisions.csv')
    try:
     if collision_file.stat().st_mtime_ns<runs['native']['started_ns']:raise ValueError('stale wall observer evidence')
     collision_lines=collision_file.read_text().splitlines()
     comp['native_wall_controller_passes']=sum(1 for line in collision_lines if len(line.split(','))==5 and [int(x) for x in line.split(',')][1:3]==[16,8] and int(line.split(',')[-1])>0)
     comp['native_wall_controller_evidence']={'path':str(collision_file),'sha256':digest(collision_file)}
    except (OSError,ValueError):comp['native_wall_controller_passes']=0
    missing=coverage(comp,spec.get('required',{}));result.update(comparison=comp,missing_coverage=missing,status='different' if comp['active_state_status']!='passed' else 'unverified' if missing or comp['frames_native']!=spec['frames'] else 'passed' if comp['status']=='passed' else 'equivalent_active_state')
    try:
     saves=compare_saved_files(Path(runs['native']['trace']).parent/'SaveGame',Path(runs['original']['trace']).parent/'SaveGame',spec.get('required_saved_files',[]))
    except OSError as ex:saves={'status':'unverified','reason':str(ex)}
    result['saved_files']=saves
    if saves['status']=='different':result['status']='different'
    elif saves['status']!='passed' and result['status']!='different':result['status']='unverified'

  if digest(tape)!=tape_hash:result.update(status='unverified',reason='Input tape changed during execution')
  (o/(name+'.json')).write_text(json.dumps(result,indent=2)+'\n');print(name+': '+result['status'],flush=True);return result
 with ThreadPoolExecutor(max_workers=a.jobs) as pool:
  for f in as_completed([pool.submit(one,spec) for spec in suite['scenarios']]):
   rows.append(f.result());(o/'progress.json').write_text(json.dumps(rows,indent=2)+'\n')
 stale_after=stale_inputs()
 tool_after=comparator_inputs();changed_tools=[name for name,want in tool_inputs.items() if tool_after.get(name)!=want]
 after=digest(binary);status='different' if any(r['status']=='different' for r in rows) else 'unverified' if before!=after or stale_after or changed_tools or any(r['status'] not in ('passed','equivalent_active_state') for r in rows) else 'scoped_pairs_passed'
 report={'schema':1,'comparator_inputs':tool_inputs,'comparator_changes_during_run':changed_tools,'run_id':run_id,'status':status,'whole_game_certified':False,'muted':True,'reference_scope':suite['reference_scope'],'suite_sha256':digest(a.suite),'binary_sha256':after,'binary_changed':before!=after,'source_changes_during_run':stale_after,'source_evidence':str(evidence_path) if evidence_path else None,'source_evidence_sha256':digest(evidence_path) if evidence_path else None,'driver_sha256':{path:digest(path) for path in suite.get('driver_inputs',[])},'scenarios':sorted(rows,key=lambda r:r['name']),'limits':['All retained bytes are compared, but only the components serialized by the trace are covered.','Native platform/service boundaries shared with the reference are not independently certified by equal traces.','No GPU pixel, PS5 driver or whole-game certification.']}
 (o/'report.json').write_text(json.dumps(report,indent=2)+'\n');print('Gameplay suite: '+status,flush=True);return 0 if status=='scoped_pairs_passed' else 1 if status=='different' else 2
if __name__=='__main__':raise SystemExit(main())
