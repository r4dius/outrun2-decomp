#!/usr/bin/env python3
from pathlib import Path
import os,subprocess,json,hashlib,argparse,sys
from run_pc_oracle import verify_input,verify_d3dx29
r=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description="Regenerate every optional original replay corpus and execute its native reader; always muted.")
p.add_argument('--build-dir',type=Path,required=True);p.add_argument('--exe',type=Path,required=True);p.add_argument('--d3dx29',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--jobs',type=int,default=2)
a=p.parse_args();build=a.build_dir.resolve(strict=True);exe=a.exe.resolve(strict=True);dll=str(a.d3dx29.resolve(strict=True));out=a.out.resolve()
if not 1<=a.jobs<=8:p.error('jobs must be 1..8')
if out in (r,exe,Path(dll)) or out in exe.parents or out in Path(dll).parents:p.error('outputs must be separate from original inputs')
verify_input(exe);verify_d3dx29(Path(dll));out.mkdir(parents=True,exist_ok=True)
env=dict(os.environ,OR2_MUTE='1',SDL_AUDIODRIVER='dummy',SDL_VIDEODRIVER='dummy',OR2_EXE=str(exe))
rows=[]
def run(name,cmd,extra=None,timeout=180):
 log=out/(name+'.log')
 with log.open('w') as f:
  try:code=subprocess.run([str(x) for x in cmd],cwd=r,env=dict(env,**(extra or {})),stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
  except subprocess.TimeoutExpired:code=None
 row={'name':name,'returncode':code,'status':'passed' if code==0 else 'failed','command':[str(x) for x in cmd],'log':str(log)};rows.append(row)
 print(name+': '+row['status'],flush=True);return code==0
recipes=[('snapshot-out','wheels','replay_wheels'),('spline-snapshot-out','spline','test_course_spline_golden'),('course-query-snapshot-out','query','test_course_query_golden'),('world-snapshot-out','world','test_course_world_golden'),('ground-snapshot-out','ground','test_ground_golden'),('wall-snapshot-out','wall','test_wall_geometry_golden'),('wall-response-snapshot-out','response','test_wall_response_golden'),('wall-rebound-snapshot-out','rebound','test_wall_rebound_golden'),('crash-snapshot-out','crash','test_crash_golden'),('crash-entry-snapshot-out','entry','test_crash_entry_golden')]
if run('build',['cmake','--build',build,'--target',*(x[2] for x in recipes),'test_race_manager_replay','-j'+str(a.jobs)],timeout=900):
 selectors={'wheels':'all','spline':'course_spline_all','query':'course_query_all','world':'course_world_all','ground':'ground_all','wall':'wall_geometry_all','response':'wall_response_all','rebound':'wall_rebound_all','crash':'crash_all','entry':'crash_entry_all'}
 for cw in ('037f','027f','007f'):
  for flag,stem,target in recipes:
   cmd=[sys.executable,'tools/run_pc_oracle.py',exe,'--runner',build/'compare_pc','--routine',selectors[stem],'--cases','256','--x87-control','0x'+cw,'--d3dx29',dll,'--out',out/('capture-'+stem+'-'+cw+'.json'),'--'+flag,out/(stem+'-'+cw+'.bin')]
   if run('capture-'+stem+'-'+cw,cmd):
    data=out/(stem+'-'+cw+'.bin')
    if data.is_file():
     run(stem+'-'+cw,[build/target,data]);rows[-1]['input_sha256']=hashlib.sha256(data.read_bytes()).hexdigest()
    else:rows.append({'name':stem+'-'+cw,'status':'unverified','reason':'No captured input'})
  if (out/('wheels-'+cw+'.bin')).exists():run('poisoned-wheels-'+cw,[build/'replay_wheels',out/('wheels-'+cw+'.bin'),'--poison-guest-pointers'])
 data=out/'race-manager.bin'
 if run('capture-race-manager',[sys.executable,'tools/run_pc_oracle.py',exe,'--runner',build/'compare_pc','--routine','race_manager_probe','--cases','256','--x87-control','0x007f','--out',out/'race-manager-original.json'],{'OR2_RACE_MANAGER_REPLAY':str(data)}):
  run('race-manager-replay',[build/'test_race_manager_replay',data])
report={'muted':True,'status':'passed' if rows and all(x['status']=='passed' for x in rows) else 'issues_found','checks':rows}
(out/'report.json').write_text(json.dumps(report,indent=2)+'\n')

raise SystemExit(0 if report['status']=='passed' else 1)
