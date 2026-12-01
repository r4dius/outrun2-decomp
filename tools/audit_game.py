#!/usr/bin/env python3
"""Whole-project validation entry point, without audio or manual gameplay.

Discovers CMake tests and every declared original-code probe, rather than a C2C
allowlist. Original probes are scoped comparisons, not complete game replays.
Failures, absent tests, skipped tests, signals and empty reports remain visible.
No source-gap baseline is changed by this tool. Commercial inputs stay external.
"""
from __future__ import annotations
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

from audit_runtime import ROOT, aggregate_status, source_manifest, test_evidence
from run_pc_oracle import ROUTINES, verify_input, verify_d3dx29
from validate_runtime_log import inspect as inspect_runtime_log


def original_counts(value):
    """Normalize the existing oracle schemas without accepting empty work."""
    if not isinstance(value, dict):return None
    count=value.get('total_cases',value.get('cases'));mismatches=value.get('total_mismatching_cases')
    valid=lambda n:isinstance(n,int) and not isinstance(n,bool) and n>=0
    if count is None:
        rows=value.get('results')
        observations=value.get('observations')
        if rows is None and isinstance(observations,list) and observations:
            # VM diagnostics with only original EAX samples are not comparisons.
            if any(not isinstance(row,dict) or not isinstance(row.get('native_match'),bool) for row in observations):return None
            count=len(observations)
            if sum(not row['native_match'] for row in observations)!=mismatches:return None
            return count,mismatches
        if not isinstance(rows,list) or not rows:return None
        if any(not isinstance(row,dict) or not valid(row.get('cases')) or not valid(row.get('mismatch')) or row['mismatch']>row['cases'] for row in rows):return None
        count=sum(row['cases'] for row in rows)
        if sum(row['mismatch'] for row in rows)!=mismatches:return None
    if not valid(count) or count==0 or not valid(mismatches):return None
    return count,mismatches


def original_evidence(code,value):
    counts=original_counts(value)
    if counts is None:return 'unverified'
    return 'passed' if code==0 and counts[1]==0 else 'failed'


def mode_detector_proved(code,value):
    return (code==1 and original_evidence(code,value)=='failed'
            and value.get('total_mismatching_cases',0)>0
            and isinstance(value.get('first_divergence'),dict)
            and value['first_divergence'].get('scope')=='mode_state'
            and isinstance(value.get('scope'),dict)
            and value['scope'].get('original_text_restored') is True
            and value.get('scope',{}).get('retained_state') is True
            and value.get('mode_count')==37 and value.get('ordered_mode_pairs')==1369)


def read_configuration(build):
    result={}
    cache=build/'CMakeCache.txt'
    if not cache.is_file():return result
    for line in cache.read_text().splitlines():
        if '=' in line and not line.startswith(('#','//')):
            key,val=line.split('=',1);key=key.split(':',1)[0]
            if key.startswith('OR2_') or key in ('CMAKE_BUILD_TYPE','CMAKE_CXX_COMPILER','CMAKE_CXX_FLAGS'):result[key]=val
    return result


def cmake_test_targets(build):
    """Use CMake's evaluated target graph, including platform subdirectories."""
    reply = build/'.cmake/api/v1/reply'
    index = json.loads(max(reply.glob('index-*.json'), key=lambda p:p.stat().st_mtime).read_text())
    model = json.loads((reply/index['reply']['client-or2-audit']['codemodel-v2']['jsonFile']).read_text())
    targets = set()
    for config in model['configurations']:
        for ref in config['targets']:
            target = json.loads((reply/ref['jsonFile']).read_text())
            if target.get('type') != 'EXECUTABLE':
                continue
            name = target['name']
            if any(source.get('path','').replace('\\','/').startswith('tests/') for source in target.get('sources',[])) or name.startswith(('test_', 'x87_platform_selftest')) or name in ('host_nro','compare_pc','replay_wheels','game_selftest','bulk_selftest','x87_getter_selftest','zlib_exe_check'):
                targets.add(name)
    return sorted(targets)


def subsystem(name):
    # Navigation aid only; this does not attribute mode coverage to a leaf test.
    if any(n in name for n in ('frontend','title','license','name_entry','rankings','menu')):return 'frontend_saves_results'
    if any(n in name for n in ('hud','navi','mission','request')):return 'hud_missions'
    if any(n in name for n in ('ghost','record_car')):return 'ghosts_time_attack'
    if any(n in name for n in ('collision','wall','crash','wrecker','ground','impact','crush')):return 'collisions_crashes'
    if any(n in name for n in ('render','draw','sprite','rob_','scene','reflection','sky','pmt','camera','particle','motion','char_grip','course_objects','object_db')):return 'rendering_animation'
    if any(n in name for n in ('course','road','r045','r046','r075','r076','r077','r078')):return 'courses_routes_streaming'
    if any(n in name for n in ('net','online')):return 'network'
    if any(n in name for n in ('race','racer','arcade','ending','car_services')):return 'race_lifecycle'
    if name.startswith(('r05','r06','r07','r08','r09')):return 'events_modes_loop'
    return 'driving_math_input'


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--build-dir',type=Path,required=True)
    p.add_argument('--oracle-build-dir',type=Path,help='Separate original-behavior profile (enhancements OFF); production tests retain their own settings')
    p.add_argument('--exe',type=Path,required=True)
    p.add_argument('--d3dx29',type=Path,required=True)
    p.add_argument('--assets',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--cases',type=int,default=32)
    p.add_argument('--jobs',type=int,default=2)
    p.add_argument('--timeout',type=int,default=120)
    p.add_argument('--routines',nargs='+',help='Explicit investigation subset; omitted probes remain unverified')
    p.add_argument('--oracles-only',action='store_true',help='Reuse a built runner; no production CTest evidence')
    p.add_argument('--gameplay-suite',type=Path,help='Explicit native/original gameplay manifest; unverified scenarios fail this audit')
    a=p.parse_args()
    if not (1<=a.jobs<=8 and 1<=a.cases<=100000 and 5<=a.timeout<=1800):p.error('invalid jobs, cases or timeout')
    if sys.platform!='linux' or platform.machine().lower() not in ('x86_64','amd64'):p.error('original execution requires Linux x86-64')
    exe=a.exe.resolve(strict=True);dll=a.d3dx29.resolve(strict=True);assets=a.assets.resolve(strict=True)
    build=a.build_dir.resolve();out=a.out.resolve()
    oracle_build=a.oracle_build_dir.resolve() if a.oracle_build_dir else build
    if a.oracle_build_dir and oracle_build==build:p.error('the original-behavior profile must use a separate directory')
    if not assets.is_dir():p.error('--assets is not a directory')
    # Refuse an output inside the commercial input tree, or containing an input file.
    if out==assets or assets in out.parents or any(out==x or out in x.parents for x in (exe,dll)):p.error('audit outputs must be separate from original inputs')
    digest=verify_input(exe);dll_digest=verify_d3dx29(dll)
    declared=sorted(set(ROUTINES));selected=a.routines or declared
    if set(selected)-set(declared):p.error('unknown routine(s): '+str(sorted(set(selected)-set(declared))))
    selected=list(dict.fromkeys(selected))
    out.mkdir(parents=True,exist_ok=True)
    (out/'report.json').write_text(json.dumps({'status':'running','whole_game_certified':False})+'\n')
    before=source_manifest()
    env=dict(os.environ,OR2_EXE=str(exe),OR2_MUTE='1',SDL_AUDIODRIVER='dummy',SDL_VIDEODRIVER='dummy',
             OR2_GAME_DIR=str(assets),OR2_CARS_DIR=str(assets/'Cars'),OR2_GHOSTS_DIR=str(assets/'Ghosts'),
             OR2_HOST_TEST_OUTPUT=str(out/'host-lifecycle'/datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')))
    checks=[]
    def run(name,cmd,timeout=1800,print_status=True):
        start=time.monotonic();log=out/(name+'.log')
        try:
            with log.open('w') as f:code=subprocess.run([str(x) for x in cmd],cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
        except (OSError,subprocess.TimeoutExpired) as e:
            with log.open('a') as f:f.write('\nExecution unavailable: '+str(e)+'\n')
            code=None
        row={'name':name,'status':'passed' if code==0 else 'failed','returncode':code,'seconds':round(time.monotonic()-start,3),'log':str(log),'command':[str(x) for x in cmd]}
        checks.append(row)
        if print_status:print(name+': '+row['status'],flush=True)
        return row
    if not a.oracles_only:
        run('strict_and_connected', [sys.executable,ROOT/'tools/audit_runtime.py','--build-dir',build,'--exe',exe,'--d3dx29',dll,'--assets',assets,'--out',out/'integration','--cases',a.cases,'--jobs',a.jobs])
        query=build/'.cmake/api/v1/query/client-or2-audit';query.mkdir(parents=True,exist_ok=True);(query/'codemodel-v2').touch()
        configured=run('configure_all',['cmake','-S',ROOT,'-B',build])['status']=='passed'
        targets=cmake_test_targets(build) if configured else []
        (out/'targets.json').write_text(json.dumps(targets,indent=2)+'\n')
        if targets:
            production_targets=[n for n in targets if not a.oracle_build_dir or n not in ('game_selftest','bulk_selftest','x87_getter_selftest','zlib_exe_check')]
            run('build_all_tests',['cmake','--build',build,'--target',*production_targets,'-j'+str(a.jobs)],3600)
            info=subprocess.run(['ctest','--test-dir',str(build),'--show-only=json-v1'],env=env,capture_output=True,text=True,check=True)
            inventory=json.loads(info.stdout);(out/'test-inventory.json').write_text(json.dumps(inventory,indent=2)+'\n')
            expected=[t['name'] for t in inventory['tests']]
            xml=out/'ctest.xml'
            if xml.exists():xml.unlink()
            row=run('all_production_tests',['ctest','--test-dir',build,'--output-on-failure','--timeout','300','--output-junit',xml],7200)
            try:evidence=test_evidence(xml,expected)
            except (OSError,ValueError,ET.ParseError):evidence={n:'unverified' for n in expected}
            row['cases']=evidence
            if not evidence or set(evidence.values())!={'passed'}:row['status']='failed' if 'failed' in evidence.values() else 'unverified'
    else:
        checks.append({'name':'production_tests','status':'unverified','reason':'--oracles-only'})
        run('build_original_runner',['cmake','--build',build,'--target','compare_pc','-j'+str(a.jobs)],3600)
    if not a.oracles_only:
        # These are actual application scenarios, not mock-service unit logs.
        logs=[f for f in Path(env['OR2_HOST_TEST_OUTPUT']).rglob('*.txt') if f.name in ('trace.txt','with-exe.txt','first-launch.txt','cache.txt')]
        runtime_logs=[]
        for log in sorted(logs):
            value=inspect_runtime_log(log.read_text(errors='replace'))
            runtime_logs.append({'log':str(log),'sha256':hashlib.sha256(log.read_bytes()).hexdigest(),**value})
        (out/'host-runtime-logs.json').write_text(json.dumps(runtime_logs,indent=2)+'\n')
        checks.append({'name':'actual_host_runtime_logs','status':'unverified' if not runtime_logs else 'passed' if all(v['clean'] for v in runtime_logs) else 'failed','logs':str(out/'host-runtime-logs.json')})
    runner_ready=True
    if a.oracle_build_dir:
        production_configuration=read_configuration(build)
        configured=run('configure_original_behavior',['cmake','-S',ROOT,'-B',oracle_build,
            '-DOR2_BUILD_PC_ORACLE=ON','-DOR2_ENHANCEMENTS=OFF','-DOR2_NO_TRANSLATIONS=OFF',
            '-DOR2_X87_FAST='+production_configuration.get('OR2_X87_FAST','OFF'),
            '-DOR2_EXE='+str(exe),'-DOR2_PC_EXECUTABLE='+str(exe),'-DOR2_PC_ASSET_ROOT='+str(assets)])['status']=='passed'
        runner_ready=configured and run('build_original_behavior',['cmake','--build',oracle_build,'--target','compare_pc','-j'+str(a.jobs)],3600)['status']=='passed'
    folder=out/'original';folder.mkdir(exist_ok=True)
    def probe(name):
        report=folder/(name+'.json');log=folder/(name+'.log')
        if not runner_ready:return {'name':name,'subsystem':subsystem(name),'status':'unverified','reason':'Original runner build failed'}
        if report.exists():report.unlink()
        cmd=[sys.executable,ROOT/'tools/run_pc_oracle.py',exe,'--runner',oracle_build/'compare_pc','--routine',name,
             '--d3dx29',dll,'--cases',a.cases,'--x87-control','0x007f','--timeout',a.timeout,'--out',report]
        start=time.monotonic()
        try:
            with log.open('w') as f:code=subprocess.run([str(x) for x in cmd],cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=a.timeout+15).returncode
        except (OSError,subprocess.TimeoutExpired) as e:
            with log.open('a') as f:f.write('\nProbe unavailable: '+str(e)+'\n')
            code=None
        try:value=json.loads(report.read_text())
        except (OSError,ValueError):value=None
        state=original_evidence(code,value)
        # Exit 2 denotes failed execution/setup, not a demonstrated native discrepancy.
        if code not in (0,1):state='unverified'
        return {'name':name,'subsystem':subsystem(name),'status':state,'returncode':code,
                'total_cases':original_counts(value)[0] if original_counts(value) else None,
                'mismatches':value.get('total_mismatching_cases') if value else None,
                'seconds':round(time.monotonic()-start,3),'report':str(report),'log':str(log),
                'evidence_kind':'original_scoped_probe','command':[str(x) for x in cmd]}
    if not a.oracles_only:
        row=run('retained_original_replays',[sys.executable,ROOT/'tools/audit_replays.py','--build-dir',oracle_build,'--exe',exe,'--d3dx29',dll,'--out',out/'retained','--jobs',a.jobs],3600)
    if not a.oracles_only:
        run('bounded_legacy_selftests',[sys.executable,ROOT/'tools/audit_selftests.py','--build-dir',oracle_build,'--exe',exe,'--assets',assets,'--out',out/'selftests','--jobs',a.jobs],3600)
    runner=oracle_build/'compare_pc'
    runner_before=hashlib.sha256(runner.read_bytes()).hexdigest() if runner.is_file() else None
    results=[]
    with ThreadPoolExecutor(max_workers=a.jobs) as pool:
        pending={pool.submit(probe,n):n for n in selected}
        for f in as_completed(pending):
            row=f.result();results.append(row)
            (out/'oracle-progress.json').write_text(json.dumps(sorted(results,key=lambda r:r['name']),indent=2)+'\n')
            if row['status']!='passed' or len(results)%20==0:print('original '+str(len(results))+'/'+str(len(selected))+': '+row['name']+' '+row['status'],flush=True)
    omitted=sorted(set(declared)-set(selected))
    states={r['status'] for r in results}
    checks.append({'name':'all_declared_original_probes','status':'failed' if 'failed' in states else 'unverified' if omitted or not results or states!={'passed'} else 'passed','cases':sorted(results,key=lambda r:r['name']),'omitted':omitted})
    control=out/'mode-detector.json'
    if control.exists():control.unlink()
    row=run('mode_transition_detector',[sys.executable,ROOT/'tools/run_pc_oracle.py',exe,'--runner',oracle_build/'compare_pc',
            '--routine','runtime_mode_chain_probe','--cases','1','--x87-control','0x007f','--inject-mismatch','--out',control],180,print_status=False)
    try:value=json.loads(control.read_text())
    except (OSError,ValueError):value=None
    row['status']='passed' if mode_detector_proved(row['returncode'],value) else 'failed'
    row['expected']='Dropped native callback transition must diverge at mode_state, not merely fail execution'
    print('mode_transition_detector: '+row['status'],flush=True)
    for name in ('vorbis_read_wrapper_probe','frontend_stack_chain_probe','runtime_frontend_gate_probe','animation_track_chain_probe','async_slot_selection_probe','sprite_2d_flush_probe'):
        output=out/(name+'-detector.json')
        if output.exists():output.unlink()
        row=run(name+'_detector',[sys.executable,ROOT/'tools/run_pc_oracle.py',exe,'--runner',oracle_build/'compare_pc','--routine',name,'--d3dx29',dll,'--cases','8','--x87-control','0x007f','--inject-mismatch','--out',output],180,print_status=False)
        try:value=json.loads(output.read_text())
        except (OSError,ValueError):value=None
        row['status']='passed' if row['returncode']==1 and original_evidence(1,value)=='failed' and value.get('mismatch_injection') is True and value.get('total_mismatching_cases',0)>0 else 'failed'
        row['expected']='Deliberately incorrect native value must produce a measured mismatch; execution failure is insufficient'
        print(row['name']+': '+row['status'],flush=True)
    if a.gameplay_suite:
        run('retained_gameplay_pairs',[sys.executable,ROOT/'tools/audit_gameplay.py','--suite',a.gameplay_suite.resolve(strict=True),'--out',out/'gameplay','--jobs',min(a.jobs,4)],7200)
    runner_after=hashlib.sha256(runner.read_bytes()).hexdigest() if runner.is_file() else None
    if not runner_before or runner_before!=runner_after:checks.append({'name':'stable_oracle_binary','status':'failed','reason':'Runner absent or replaced during the sweep'})
    configuration=read_configuration(build)
    original_configuration=read_configuration(oracle_build)
    after=source_manifest();changed=sorted(k for k in before.keys()|after.keys() if before.get(k)!=after.get(k))
    summary={s:sum(r['status']==s for r in results) for s in ('passed','failed','unverified')}
    result={'schema':1,'created_utc':datetime.now(timezone.utc).isoformat(),'status':aggregate_status(checks,changed),
            'whole_game_certified':False,'muted':True,'original_sha256':digest,'d3dx_sha256':dll_digest,
            'source_changes_during_run':changed,'source_inputs':len(after),'oracle_summary':summary,'checks':checks,
            'build_configuration':configuration,'original_build_configuration':original_configuration,'runner_sha256':runner_after,'runner_changed_during_sweep':runner_before!=runner_after,
            'scope':'All registered host tests, all declared original-code probes, strict source checks and retained connected chain',
            'coverage_limits':['A scoped original probe can substitute services; read its report before treating a call chain as closed.',
                               'Unit tests are not full race replays. A passing subsystem does not certify every mode or mode transition.',
                               'GPU pixels, console drivers and every full course progression remain unverified unless separately recorded.']}
    (out/'sources.json').write_text(json.dumps(after,indent=2)+'\n');(out/'report.json').write_text(json.dumps(result,indent=2)+'\n')
    print('Whole-project audit: '+result['status']+'; original probes '+str(summary)+'; '+str(out/'report.json'),flush=True)
    return 0 if result['status']=='selected_checks_passed' else 1


if __name__=='__main__':raise SystemExit(main())
