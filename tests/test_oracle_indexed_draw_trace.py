#!/usr/bin/env python3
"""Real emitted x86 indexed-UP recorder and extracted native/guest controls."""
from pathlib import Path
import argparse,hashlib,json,os,platform,resource,shutil,subprocess,sys,tempfile

def main():
 parser=argparse.ArgumentParser();parser.add_argument('--compiler',required=True);parser.add_argument('--out',type=Path,required=True);args=parser.parse_args()
 root=Path(__file__).resolve().parents[1];oracle=root/'tools/oracle';args.out.mkdir(parents=True,exist_ok=True)
 setarch=shutil.which('setarch')
 if not setarch:raise RuntimeError('Fixed-address comparator controls require setarch from util-linux; no equality credited')
 prefix=[setarch,platform.machine(),'-R']
 out=Path(tempfile.mkdtemp(prefix='run-',dir=args.out.resolve()))
 source=(oracle/'rob_flag_draw_probe.inc').read_text();start=source.index('        void draw_indexed_primitive_up(');i=source.index('{',start)+1;depth=1
 while depth:
  if source[i]=='{':depth+=1
  elif source[i]=='}':depth-=1
  i+=1
 (out/'native_method.inc').write_text(source[start:i]+'\n')
 start=source.index('            case 84:');end=source.index('            case 0x4002:',start)
 (out/'guest_case.inc').write_text(source[start:end])
 binary=out/'fixture';command=[args.compiler,'-std=c++20','-O2','-no-pie','-I'+str(out),'-I'+str(oracle),str(root/'tests/support/oracle_indexed_draw_trace_fixture.cpp'),str(oracle/'compat32.S'),'-o',str(binary)]
 compiled=subprocess.run(command,capture_output=True,text=True);(out/'compile.log').write_text(compiled.stdout+compiled.stderr)
 if compiled.returncode:
  print(compiled.stdout+compiled.stderr,file=sys.stderr);raise RuntimeError('Indexed comparator controls failed to compile; no detection/equality credited')
 modes=['index-tail','vertex-tail','layout','offset','guard','zero','format','product','index-overflow','offset-overflow','capacity','truncated','stride','null-index','null-vertex','padding']
 rows=[]
 def no_core():resource.setrlimit(resource.RLIMIT_CORE,(0,0))
 for mode in modes:
  p=subprocess.run(prefix+[str(binary),mode],cwd=out,capture_output=True,text=True,preexec_fn=no_core)
  (out/(mode+'.stdout')).write_text(p.stdout);(out/(mode+'.stderr')).write_text(p.stderr)
  rows.append(dict(case=mode,returncode=p.returncode));print(p.stdout,end='')
  if p.returncode:print(p.stderr,file=sys.stderr)
 result=dict(schema=1,cases=rows,compile_argv=command,per_process_launcher=prefix,fixed_layout_verified_by_fixture=True,binary_sha256=hashlib.sha256(binary.read_bytes()).hexdigest(),sources={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [oracle/'fake_d3d9.inc',oracle/'draw_primitive_payload.hpp',oracle/'rob_flag_draw_probe.inc',oracle/'compat32.S',root/'tests/support/oracle_indexed_draw_trace_fixture.cpp']},original_game_or_function_executed=False,whole_game_certified=False)
 (out/'result.json').write_text(json.dumps(result,indent=2)+'\n');print('Indexed comparator proof:',out/'result.json')
 return int(any(x['returncode'] for x in rows))
if __name__=='__main__':raise SystemExit(main())
