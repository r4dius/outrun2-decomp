#!/usr/bin/env python3
"""Execute the real x86 draw logger and extracted public recorder/decoder.

These are comparator controls, not original-game or rendering equivalence.
"""
from pathlib import Path
import argparse,hashlib,json,os,platform,re,resource,shutil,subprocess,sys,tempfile

def main():
 parser=argparse.ArgumentParser();parser.add_argument('--compiler',required=True);parser.add_argument('--out',type=Path,required=True);args=parser.parse_args()
 root=Path(__file__).resolve().parents[1];oracle=root/'tools/oracle';args.out.mkdir(parents=True,exist_ok=True)
 setarch=shutil.which('setarch')
 if not setarch:raise RuntimeError('Fixed-address comparator controls require setarch from util-linux; no equality credited')
 prefix=[setarch,platform.machine(),'-R']
 out=Path(tempfile.mkdtemp(prefix='run-',dir=args.out.resolve()))
 source=(oracle/'shadow_volume_probe.inc').read_text();start=source.index('        void draw_primitive_up(');i=source.index('{',start)+1;depth=1
 while depth:
  if source[i]=='{':depth+=1
  elif source[i]=='}':depth-=1
  i+=1
 (out/'native_method.inc').write_text(source[start:i]+'\n')
 cases=re.findall(r'            case 83:\{[^\n]+',source)
 if len(cases)!=1:raise RuntimeError('Ambiguous actual DrawPrimitiveUP decoder')
 (out/'guest_case.inc').write_text(cases[0]+'\n')
 binary=out/'fixture';command=[args.compiler,'-std=c++20','-O2','-no-pie','-I'+str(out),'-I'+str(oracle),str(root/'tests/support/oracle_draw_trace_fixture.cpp'),str(oracle/'compat32.S'),'-o',str(binary)]
 compile_result=subprocess.run(command,capture_output=True,text=True);(out/'compile.log').write_text(compile_result.stdout+compile_result.stderr)
 if compile_result.returncode:
  print(compile_result.stdout+compile_result.stderr,file=sys.stderr);raise RuntimeError('Comparator fixture failed to compile; no detection/equality credited')
 modes=['tail','types','guard','zero','invalid','overflow','stride','product','capacity','logcap','pointer','odd'];rows=[]
 def no_core():resource.setrlimit(resource.RLIMIT_CORE,(0,0))
 for mode in modes:
  p=subprocess.run(prefix+[str(binary),mode],cwd=out,capture_output=True,text=True,preexec_fn=no_core)
  (out/(mode+'.stdout')).write_text(p.stdout);(out/(mode+'.stderr')).write_text(p.stderr)
  rows.append(dict(case=mode,returncode=p.returncode));print(p.stdout,end='')
  if p.returncode:print(p.stderr,file=sys.stderr)
 result=dict(schema=1,cases=rows,compile_argv=command,per_process_launcher=prefix,fixed_layout_verified_by_fixture=True,binary_sha256=hashlib.sha256(binary.read_bytes()).hexdigest(),sources={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [oracle/'fake_d3d9.inc',oracle/'draw_primitive_payload.hpp',oracle/'shadow_volume_probe.inc',oracle/'compat32.S',root/'tests/support/oracle_draw_trace_fixture.cpp']},original_game_executed=False,whole_game_certified=False)
 (out/'result.json').write_text(json.dumps(result,indent=2)+'\n');print('Comparator proof:',out/'result.json')
 return int(any(row['returncode'] for row in rows))

if __name__=='__main__':raise SystemExit(main())
