#!/usr/bin/env python3
"""Execute every compiled legacy comparator entry in its own bounded process.

Random synthetic states are exploratory evidence, not full gameplay. Invalid
states that throw on both sides, missing references, empty work and timeouts
are unverified. One infinite native loop cannot hide all later entries.
"""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor, as_completed
import argparse, hashlib, json, os, re, subprocess, sys
from run_pc_oracle import verify_input

ROOT=Path(__file__).resolve().parents[1]

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--build-dir',type=Path,required=True);p.add_argument('--exe',type=Path,required=True)
 p.add_argument('--assets',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
 p.add_argument('--jobs',type=int,default=2);p.add_argument('--trials',type=int,default=32);p.add_argument('--timeout',type=int,default=10)
 a=p.parse_args()
 if not (1<=a.jobs<=8 and 1<=a.trials<=10000 and 1<=a.timeout<=300):p.error('invalid bounds')
 b=a.build_dir.resolve(strict=True);exe=a.exe.resolve(strict=True);assets=a.assets.resolve(strict=True);o=a.out.resolve()
 if o==assets or assets in o.parents or o==exe or o in exe.parents:p.error('outputs must be separate from commercial inputs')
 digest=verify_input(exe);o.mkdir(parents=True,exist_ok=True)
 meta={key:ROOT/'work/decomp/verify'/name for key,name in [('BULK_POPS','bulk_pops_all.txt'),('BULK_ARGC','bulk_argc_all.txt')]}
 if any(not f.is_file() for f in meta.values()):p.error('argument metadata is missing; no guessed ABI')
 env=dict(os.environ,OR2_EXE=str(exe),OR2_MUTE='1',SDL_AUDIODRIVER='dummy',SDL_VIDEODRIVER='dummy',**{k:str(v) for k,v in meta.items()},**{k:str(a.trials) for k in ('GAME_TRIALS','BULK_TRIALS','X87_TRIALS')})
 rows=[];binaries={}
 def execute(name,cmd,timeout):
  log=o/(name+'.log')
  try:
   with log.open('w') as f:code=subprocess.run([str(x) for x in cmd],cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
  except (OSError,subprocess.TimeoutExpired) as e:
   code=None
   with log.open('a') as f:f.write('\nAUDIT EXECUTION INCOMPLETE: '+str(e)+'\n')
  return {'name':name,'returncode':code,'log':str(log),'command':[str(x) for x in cmd]},log.read_text(errors='replace')
 def save():
  state='failed' if any(x['status']=='failed' for x in rows) else 'unverified' if not rows or any(x['status']!='passed' for x in rows) else 'passed'
  report={'status':state,'muted':True,'original_sha256':digest,'trials':a.trials,'timeout_per_entry':a.timeout,'binaries':binaries,'argument_metadata':{k:{'path':str(v),'sha256':hashlib.sha256(v.read_bytes()).hexdigest()} for k,v in meta.items()},'checks':sorted(rows,key=lambda x:x['name']),'scope':'Every entry listed by each compiled legacy executable; random synthetic input only, not a percentage of gameplay verified.'}
  (o/'report.json').write_text(json.dumps(report,indent=2)+'\n');return state
 row,text=execute('build',['cmake','--build',b,'--target','game_selftest','bulk_selftest','x87_getter_selftest','zlib_exe_check','compare_pc','-j'+str(a.jobs)],1800)
 row['status']='passed' if row['returncode']==0 else 'unverified';rows.append(row);save()
 if row['returncode']!=0:return 2
 pending=[]
 for target in ('game_selftest','bulk_selftest','x87_getter_selftest'):
  binary=b/target;binaries[target]=hashlib.sha256(binary.read_bytes()).hexdigest()
  row,text=execute(target+'-inventory',[binary,'--list'],30)
  pcs=[x.strip() for x in text.splitlines() if re.fullmatch('[0-9a-fA-F]{6}',x.strip())]
  row.update(status='passed' if row['returncode']==0 and pcs and len(set(pcs))==len(pcs) else 'unverified',entries=len(pcs));rows.append(row);save()
  if row['status']=='passed':pending.extend((target,pc.upper()) for pc in pcs)
 row,text=execute('bulk-consumed-argument-controls',[b/'bulk_selftest','--check-service-contract'],30)
 row['status']='passed' if row['returncode']==0 and 'passed (5 controls)' in text else 'unverified';rows.append(row);save()
 def one(entry):
  target,pc=entry
  if target=='x87_getter_selftest' and pc=='5813BB':
   from audit_game import original_counts,original_evidence
   report=o/'raw-crt-atof.json'
   cmd=[sys.executable,ROOT/'tools/run_pc_oracle.py',exe,'--runner',b/'compare_pc','--routine','crt_atof','--cases',max(32,a.trials),'--x87-control','0x007f','--out',report]
   row,text=execute(target+'-'+pc,cmd,max(a.timeout,90))
   try:value=json.loads(report.read_text())
   except (OSError,ValueError):value=None
   counts=original_counts(value);row.update(status=original_evidence(row['returncode'],value),equal_cases=counts[0]-counts[1] if counts else 0,comparison_kind='raw_original_atof_C_locale',evidence=str(report))
   return row
  row,text=execute(target+'-'+pc,[b/target,pc],a.timeout)
  matches=re.findall(r'^'+pc+r' ok \((\d+) equal,',text,re.M)
  row['equal_cases']=sum(int(x) for x in matches)
  row['status']='failed' if re.search(r'^'+pc+r' DIFF\b',text,re.M) else 'passed' if row['returncode']==0 and row['equal_cases']>0 else 'unverified'
  return row
 with ThreadPoolExecutor(max_workers=a.jobs) as pool:
  for future in as_completed([pool.submit(one,x) for x in pending]):
   row=future.result();rows.append(row);save()
   if len(rows)%100==0:print('Legacy entries completed:',len(rows),flush=True)
 samples=sorted(assets.rglob('*.sz'))[:24]
 row,text=execute('zlib_exe_check',[b/'zlib_exe_check',*samples],120)
 m=re.search(r'zlib_exe_check: (\d+) same, (\d+) differ, (\d+) bytes inflated',text)
 row['status']='unverified' if row['returncode'] is None or not m or not samples else 'failed' if int(m[2]) else 'passed' if row['returncode']==0 and int(m[1])==len(samples) and int(m[3])>0 else 'unverified';rows.append(row)
 for target,digest_before in binaries.items():
  if hashlib.sha256((b/target).read_bytes()).hexdigest()!=digest_before:rows.append({'name':target+'-stable-binary','status':'unverified','reason':'Executable changed during the run'})
 state=save();print('Bounded legacy selftests:',state,flush=True);return 0 if state=='passed' else 1 if state=='failed' else 2

if __name__=='__main__':raise SystemExit(main())
