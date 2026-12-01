#!/usr/bin/env python3
"""Run strict source audits, production integration tests and original-code chains.

Example (Linux x86-64 for the original x86 code):
  python3 tools/audit_runtime.py --build-dir work/audit/host --exe /path/game.exe \
    --d3dx29 /path/d3dx9_29.dll --assets /path/game --out work/audit/integration

No game boot, screen or audio. Builds the same production objects as the game.
The report describes the actual scope; isolated arithmetic comparisons do not
certify runtime bindings. OPEN source gaps, skipped tests, failed detectors and
sources changing during validation never become an all-green result.
--static-only is explicitly incomplete. Outputs contain no commercial assets.
"""
from __future__ import annotations
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
import platform
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TESTS = {
    'c2c_live_slip_binding': 'test_c2c_slip_binding',
    'mission_runtime_projection': 'test_mission_runtime',
    'pedal_steering_input_chain': 'test_pedal_chain',
    'race_cleanup_between_modes': 'test_race_cleanup',
    'animated_object_high_rate_display': 'test_animated_object_display',
    'camera_interpolation_live_state': 'test_camera_interpolation',
    'sprite_mask_state_sequence': 'test_sprite_draw_state',
    'c2c_penalty_hud': 'test_c2c_penalty_hud',
    'texture_prefetch_race_budget': 'test_texture_prefetch',
    'd3d9_relay_ui_context': 'test_d3d9_relay',
    'd3d9_resource_lifetime': 'test_d3d9_resource_lifetime',
    'render_queue_visibility': 'test_render_queue_visibility',
    'reflection_resize': 'test_reflection_resize',
    'display_aspect': 'test_display_aspect',
    'sky_glow_toggle': 'test_sky_glow_toggle',
    'retail_sprite_sequences': 'test_retail_sprite_sequences',
    'runtime_log_failure_detection': None,
    'mirror_audit_value_arguments': None,
}


def source_manifest(root=ROOT):
    files = [root/'CMakeLists.txt']
    for folder in ('src', 'tools', 'tests', 'matching', 'ps5', 'switch', 'mac', 'linux', 'windows', 'vita', 'xbox'):
        files.extend(p for p in (root/folder).rglob('*') if p.is_file()
                     and '__pycache__' not in p.parts
                     and (p.suffix in {'.cpp', '.hpp', '.h', '.inc', '.S', '.py', '.cmake', '.txt', '.c', '.m', '.mm', '.metal', '.glsl', '.comp', '.vert', '.frag', '.json'}
                          or p.name == 'CMakeLists.txt'))
    return {p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(set(files))}


def test_evidence(xml_path, expected):
    """A skipped or absent case is not proof that an integration path passed."""
    found = {}
    for case in ET.parse(xml_path).getroot().iter('testcase'):
        name = case.get('name')
        if name in expected:
            found[name] = ('failed' if case.find('failure') is not None or case.find('error') is not None
                           else 'unverified' if case.find('skipped') is not None
                           else 'passed')
    return {name: found.get(name, 'unverified') for name in expected}


def chain_proved(returncode, report):
    if returncode != 0 or not isinstance(report, dict):
        return False
    scope = report.get('scope', {})
    return (report.get('total_cases', 0) > 0 and report.get('total_mismatching_cases') == 0
            and report.get('physics_steps', 0) > 0 and report.get('request_transitions', 0) > 0
            and scope.get('original_text_restored') is True
            and scope.get('game_service_stubs') == 0 and scope.get('retained_state') is True)


def detector_proved(returncode, report):
    # A compiler error, signal or malformed output is not a caught discrepancy.
    return (returncode == 1 and isinstance(report, dict)
            and report.get('total_cases', 0) > 0
            and report.get('total_mismatching_cases', 0) > 0
            and isinstance(report.get('first_divergence'), dict)
            and report['first_divergence'].get('scope') == 'provider_800AAC')


def aggregate_status(checks, changed):
    if changed:
        return 'stale_sources'
    states = {check['status'] for check in checks}
    if 'failed' in states:
        return 'issues_found'
    if not checks or states != {'passed'}:
        return 'incomplete'
    return 'selected_checks_passed'


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--build-dir', type=Path)
    parser.add_argument('--exe', type=Path)
    parser.add_argument('--d3dx29', type=Path)
    parser.add_argument('--assets', type=Path)
    parser.add_argument('--out', type=Path, default=ROOT/'work/audit/integration')
    parser.add_argument('--cases', type=int, default=100)
    parser.add_argument('--jobs', type=int, default=2)
    parser.add_argument('--static-only', action='store_true')
    args = parser.parse_args()
    if not 1 <= args.cases <= 100000 or not 1 <= args.jobs <= 32:
        parser.error('invalid case count or job count')
    if not args.static_only and not args.build_dir:
        parser.error('--build-dir is required unless --static-only')
    out = args.out.resolve();out.mkdir(parents=True, exist_ok=True)
    reserved = {out/name for name in ('report.json', 'sources.json', 'original_chain.json', 'detector_historical_bug.json')}
    for input_path in (args.exe, args.d3dx29):
        if input_path and input_path.resolve() in reserved:
            parser.error('an audit output would overwrite an input')
    (out/'report.json').write_text(json.dumps({'status':'running', 'whole_game_certified':False})+'\n')
    before = source_manifest()
    original_supported = sys.platform == 'linux' and platform.machine().lower() in ('x86_64', 'amd64')
    env = dict(os.environ, OR2_MUTE='1', SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    if args.exe:
        env['OR2_EXE'] = str(args.exe.resolve(strict=True))
    checks = []

    def run(name, command, timeout=600, print_status=True):
        log = out/(name+'.log')
        try:
            with log.open('w', encoding='utf-8') as stream:
                result = subprocess.run([str(x) for x in command], cwd=ROOT, env=env,
                                        stdout=stream, stderr=subprocess.STDOUT, timeout=timeout)
            code = result.returncode
        except (OSError, subprocess.TimeoutExpired) as error:
            with log.open('a', encoding='utf-8') as stream:
                stream.write('\nAudit execution failed: '+str(error)+'\n')
            code = None
        row = {'name': name, 'status': 'passed' if code == 0 else 'failed',
               'returncode': code, 'command': [str(x) for x in command], 'log': str(log)}
        checks.append(row)
        if print_status:
            print(name+': '+row['status'], flush=True)
        return row

    for script, flags in (
            ('decomp_uncovered_calls.py', ['--strict']),
            ('decomp_unwritten_mirrors.py', ['--strict']),
            ('decomp_global_writers.py', ['--check']),
            ('decomp_empty_services.py', ['--check']),
            ('decomp_stub_services.py', ['--check']),
            ('decomp_silent_catches.py', ['--check']),
            ('decomp_platform_literals.py', ['--check'])):
        run(script[:-3], [sys.executable, ROOT/'tools'/script, *flags])
    if args.exe:
        run('boot_values', [sys.executable, ROOT/'tools/decomp_boot_values.py', '--check'])
    else:
        checks.append({'name': 'boot_values', 'status': 'unverified', 'reason': 'No original executable supplied'})
    if args.static_only:
        checks.append({'name': 'runtime_and_original_chains', 'status': 'unverified', 'reason': 'Static-only run'})
    else:
        build = args.build_dir.resolve()
        configure = ['cmake', '-S', ROOT, '-B', build,
                     '-DOR2_BUILD_PC_ORACLE='+('ON' if original_supported else 'OFF'),
                     '-DOR2_ORIGINAL_CHAIN_TESTS='+('ON' if original_supported and args.exe else 'OFF')]
        if args.exe:
            configure.append('-DOR2_EXE='+str(args.exe.resolve()))
            configure.append('-DOR2_PC_EXECUTABLE='+str(args.exe.resolve()))
        if args.assets:
            configure.append('-DOR2_PC_ASSET_ROOT='+str(args.assets.resolve(strict=True)))
        configured = run('configure', configure)['status'] == 'passed'
        targets = sorted({target for target in TESTS.values() if target})
        if args.exe and original_supported:
            targets.append('compare_pc')
        built = configured and run('build', ['cmake', '--build', build, '--target', *targets, '-j'+str(args.jobs)], 1800)['status'] == 'passed'
        if built:
            xml = out/'ctest.xml'
            if xml.exists():
                xml.unlink() # own previous output, never an input
            row = run('production_integration', ['ctest', '--test-dir', build, '--output-on-failure',
                                               '--output-junit', xml, '-R', '^('+'|'.join(TESTS)+')$'], 900)
            try:
                evidence = test_evidence(xml, TESTS)
            except (OSError, ET.ParseError):
                evidence = {name: 'unverified' for name in TESTS}
            row['cases'] = evidence
            if row['status'] == 'passed' and set(evidence.values()) != {'passed'}:
                row['status'] = 'unverified'
        else:
            checks.append({'name': 'production_integration', 'status': 'unverified', 'reason': 'Build did not succeed'})
        if built and args.exe and original_supported:
            report = out/'original_chain.json'
            command = [sys.executable, ROOT/'tools/run_pc_oracle.py', args.exe.resolve(),
                       '--runner', build/'compare_pc', '--routine', 'runtime_c2c_chain_probe',
                       '--cases', str(args.cases), '--x87-control', '0x007f', '--out', report]
            if args.d3dx29:
                command += ['--d3dx29', args.d3dx29.resolve(strict=True)]
            if report.exists():
                report.unlink()
            row = run('original_producer_consumer_chain', command, 900, print_status=False)
            try:
                chain_report = json.loads(report.read_text())
            except (OSError, ValueError):
                chain_report = None
            row['status'] = 'passed' if chain_proved(row['returncode'], chain_report) else 'failed'
            print(row['name']+': '+row['status'], flush=True)
            injected = out/'detector_historical_bug.json'
            control = [str(x) for x in command]
            control[control.index('--out')+1] = str(injected)
            if injected.exists():
                injected.unlink()
            row = run('detector_historical_bug', control+['--inject-mismatch'], 900, print_status=False)
            try:
                control_report = json.loads(injected.read_text())
            except (OSError, ValueError):
                control_report = None
            row['status'] = 'passed' if detector_proved(row['returncode'], control_report) else 'failed'
            print(row['name']+': '+row['status'], flush=True)
            row['expected'] = 'Original/native discrepancy caused by the historical stale grip reader'
        else:
            checks.append({'name': 'original_producer_consumer_chain', 'status': 'unverified',
                           'reason': 'Requires built Linux x86-64 oracle and owned pinned executable'})
    configuration = {}
    if args.build_dir:
        cache = args.build_dir.resolve()/'CMakeCache.txt'
        if cache.is_file():
            for line in cache.read_text(errors='replace').splitlines():
                if '=' not in line or line.startswith(('#','//')):
                    continue
                key, value = line.split('=',1);key=key.split(':',1)[0]
                if key.startswith('OR2_') or key in ('CMAKE_BUILD_TYPE','CMAKE_CXX_COMPILER','CMAKE_CXX_FLAGS'):
                    configuration[key] = value
    after = source_manifest()
    changed = sorted(path for path in before.keys() | after.keys() if before.get(path) != after.get(path))
    status = aggregate_status(checks, changed)
    result = {'schema': 1, 'created_utc': datetime.now(timezone.utc).isoformat(), 'status': status,
              'whole_game_certified': False,
              'scope': 'Strict source checks, selected real runtime integration paths, retained original C2C producer/consumer chain',
              'source_inputs': len(after), 'source_changes_during_run': changed,
              'muted': True, 'build_configuration': configuration, 'checks': checks,
              'not_covered': ['All other state-machine sequences', 'Full race/physics/streaming lockstep',
                              'GPU pixels and console drivers', 'Undefined original behavior outside valid state constraints']}
    (out/'sources.json').write_text(json.dumps(after, indent=2)+'\n')
    (out/'report.json').write_text(json.dumps(result, indent=2)+'\n')
    print('Audit: '+status+'; report: '+str(out/'report.json'), flush=True)
    return 0 if status == 'selected_checks_passed' else 1


if __name__ == '__main__':
    raise SystemExit(main())
