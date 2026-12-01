#!/usr/bin/env python3
"""Repeat whole recorded gameplay suites, rebuilding via their explicit prepare command.

Every round uses isolated saves/processes, muted audio, fresh traces and source
hashes. Stop at the first difference or unverified run. --rounds 0 runs until
interrupted; the default performs two independent rounds. Artifacts are retained.
"""
from pathlib import Path
import argparse,json,subprocess,sys,time

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--suite',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    p.add_argument('--rounds',type=int,default=2);p.add_argument('--jobs',type=int,default=2)
    p.add_argument('--interval',type=float,default=0)
    a=p.parse_args()
    if a.rounds<0 or not 1<=a.jobs<=4 or a.interval<0:p.error('invalid rounds, jobs or interval')
    out=a.out.resolve()
    try:out.mkdir(parents=True,exist_ok=False)
    except FileExistsError:p.error('output directory already exists; choose a fresh directory')
    rows=[];number=0
    def save(status):
        (out/'report.json').write_text(json.dumps({'schema':1,'status':status,'whole_game_certified':False,'muted':True,'rounds':rows,'requested_rounds':a.rounds,'suite':str(a.suite.resolve())},indent=2)+'\n')
    try:
        while a.rounds==0 or number<a.rounds:
            number+=1;folder=out/('round-'+str(number).zfill(3))
            print('Continuous gameplay round',number,flush=True)
            with (out/('round-'+str(number).zfill(3)+'.log')).open('w') as f:
                result=subprocess.run([sys.executable,str(Path(__file__).with_name('audit_gameplay.py')),'--suite',str(a.suite.resolve()),'--out',str(folder),'--jobs',str(a.jobs)],stdout=f,stderr=subprocess.STDOUT)
            try:report=json.loads((folder/'report.json').read_text())
            except (OSError,ValueError):report={}
            good=result.returncode==0 and report.get('status')=='scoped_pairs_passed'
            rows.append({'round':number,'returncode':result.returncode,'status':report.get('status','unverified'),'report':str(folder/'report.json'),'binary_sha256':report.get('binary_sha256')})
            save('running' if good else 'issues_found')
            print('Round',number,rows[-1]['status'],flush=True)
            if not good:return 1
            if a.rounds==0 or number<a.rounds:time.sleep(a.interval)
    except KeyboardInterrupt:
        save('interrupted');return 130
    save('scoped_rounds_passed');return 0

if __name__=='__main__':raise SystemExit(main())
