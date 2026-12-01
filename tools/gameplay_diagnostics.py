"""Collect Switch gameplay isolation experiments with retained commands and raw evidence."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import socket
import time

FEATURES = ('render', 'world', 'sky', 'player', 'traffic', 'objects', 'particles', 'shadows',
            'reflections', 'bloom', 'hud', 'course-effects', 'gpu-draws', 'composite',
            'simulation', 'player-update', 'traffic-update', 'course-update',
            'effects-update', 'other-update', 'preparation', 'audio')
PRESETS = ('diag wireframe off', 'diag wireframe visible', 'diag wireframe all', 'diag panel on', 'diag panel off', 'diag all on', 'diag gpu off', 'diag render off', 'diag minimal', 'diag report',
           'diag bare', 'diag control-ui on', 'diag control-ui off', 'diag timing on', 'diag timing off', 'diag counters on', 'diag counters off', 'diag tracking on', 'diag tracking off', 'diag attribution on', 'diag attribution off', 'diag object-constants on', 'diag object-constants off', 'diag cull-groups on', 'diag cull-groups off', 'diag reset', 'diag profile off', 'diag profile cpu', 'diag profile gpu', 'diag profile both')
PRESETS += ('diag cpu-inputs on', 'diag cpu-inputs off')
PRESETS += ('diag prepared-recipes on', 'diag prepared-recipes off')
PRESETS += ('diag world-depth on', 'diag world-depth off')
PRESETS += ('diag flat-nodes on', 'diag flat-nodes off')
PRESETS += ('diag material-control on', 'diag material-control off')
PRESETS += ('diag identity-centres on', 'diag identity-centres off')
PRESETS += ('diag native-light on', 'diag native-light off')
PRESETS += ('diag pixel-uniforms on', 'diag pixel-uniforms off')
COURSE_PASS_CONTROLS = {'course-rain': 1, 'course-sun': 2, 'course-shadow': 4, 'course-headlights': 8}
PRESETS += tuple(f'diag {feature} {state}' for feature in COURSE_PASS_CONTROLS for state in ('on', 'off'))
SURFACE_CONTROLS = ('surface-batches', 'surface-cpu', 'surface-validate', 'surface-native')
PRESETS += tuple(f'diag {feature} {state}' for feature in SURFACE_CONTROLS for state in ('on', 'off'))
INDEX_CONTROLS = ('surface-index-compact', 'surface-index-cache')
PRESETS += tuple(f'diag {feature} {state}' for feature in INDEX_CONTROLS for state in ('on', 'off'))
SURFACE_MIN_RECORDS = (4, 8, 16)
PRESETS += tuple(f'diag surface-min {value}' for value in SURFACE_MIN_RECORDS)


def valid_command(command):
    if command in PRESETS:
        return True
    if command.startswith('diag solo '):
        return command[10:] in FEATURES[1:12] + FEATURES[15:]
    return any(command == f'diag {feature} {state}' for feature in FEATURES for state in ('on', 'off'))


def parse_report(text):
    """Parse facts only; subtraction is not an exclusive CPU/GPU attribution."""
    headers = list(re.finditer(r'\[gameplay diagnostic\] generation=\d+ mode=\d+ samples=\d+', text))
    if headers:
        text = text[headers[-1].start():]
    summaries = re.findall(r'\[gameplay diagnostic\] frame p50=([\d.]+) p95=([\d.]+) p99=([\d.]+) max=([\d.]+) ms', text)
    work = re.findall(r'\[gameplay work\] nodes=(\d+) outside=(\d+) queued=(\d+) queue-full=(\d+) draws=(\d+) primitives=(\d+) suppressed-draws=(\d+)', text)
    result = {'report_received': False,
              'generations': re.findall(r'\[gameplay diagnostic\] generation=(\d+) mode=(\d+) samples=(\d+) warmup=(\d+)', text)}
    if result['generations']:
        generation, mode, _, _ = result['generations'][-1]
        result['report_received'] = f'[gameplay report end] generation={generation} mode={mode}' in text
    scene = re.findall(r'\[gameplay scene\] ([^\n]+)', text)
    if scene:
        result['scene_signature'] = scene[-1].strip()
    if summaries:
        result['frame_elapsed_ms'] = dict(zip(('p50', 'p95', 'p99', 'maximum'), map(float, summaries[-1])))
    if work:
        result['work_totals'] = dict(zip(('nodes', 'frustum_rejected', 'queued', 'queue_full', 'draws', 'primitives', 'suppressed_draws'), map(int, work[-1])))
    observation = re.findall(r'\[gameplay diagnostic\] timing=([01]) counters=([01]) observed-frames=(\d+);', text)
    if observation:
        timed, counted, frames = observation[-1]
        result.update(group_timing_enabled=timed == '1', work_counters_enabled=counted == '1', observed_frames=int(frames))
    elif work:
        result['work_counters_enabled'] = True
    course = re.findall(r'\[gameplay course passes\] enabled-mask=(\d+) requested-mask=(\d+);', text)
    if course:
        result['course_passes'] = dict(zip(('enabled_mask', 'requested_mask'), map(int, course[-1])))
    def observed(value, convert):
        return None if value == 'Disabled' else convert(value)
    result['features'] = [dict(zip(('key','state','skipped','cpu_ms','calls'), (key,state,observed(skipped,int),observed(cpu,float),observed(calls,int))))
                          for key,state,skipped,cpu,calls in re.findall(r'\[gameplay feature\] ([\w-]+)=(enabled|disabled) skipped=(\d+|Disabled) cpu-ms=([\d.]+|Disabled) calls=(\d+|Disabled)',text)]
    result['resources'] = [dict(zip(('handle','kind','references','parent','width','height','levels','host_bytes','payload_bytes','retiring'),map(int,row)))
                           for row in re.findall(r'\[gameplay resource\] handle=(\d+) kind=(\d+) refs=(\d+) parent=(\d+) size=(\d+)x(\d+) levels=(\d+) host=(\d+) payload=(\d+) retiring=(\d+)',text)]
    recipes = re.findall(r'^\[prepared recipes\] (.*)$', text, re.M)
    if recipes:
        result['prepared_original_recipes'] = {key: int(value) for key, value in re.findall(r'([a-z_]+)=(\d+)', recipes[-1])}
    depth = re.findall(r'\[gameplay world depth\] supported=([01]) enabled=([01]) pending=(-?[0-9]+);', text)
    if depth:
        result['world_depth'] = dict(zip(('supported','enabled','pending'), map(int, depth[-1])))
    flat = re.findall(r'\[gameplay flat nodes\] enabled=([01]) pending=(-?[0-9]+);', text)
    if flat:
        result['flat_nodes'] = dict(zip(('enabled','pending'), map(int, flat[-1])))
    flat_work = re.findall(r'^\[flat nodes\] (.*)$', text, re.M)
    if flat_work:
        result['flat_node_work'] = {key: int(value) for key, value in re.findall(r'([a-z_]+)=(\d+)', flat_work[-1])}
    material = re.findall(r'\[gameplay material control\] enabled=([01]) pending=(-?[0-9]+);', text)
    if material:
        result['material_control'] = dict(zip(('enabled','pending'), map(int, material[-1])))
    identity = re.findall(r'\[gameplay identity centres\] enabled=([01]) pending=(-?[0-9]+);', text)
    if identity:
        result['identity_centres'] = dict(zip(('enabled','pending'), map(int, identity[-1])))
    identity_work = re.findall(r'^\[identity world\] (.*)$', text, re.M)
    if identity_work:
        result['identity_centres_work'] = {key: int(value) for key, value in re.findall(r'([a-z_]+)=(\d+)', identity_work[-1])}
    native_light = re.findall(r'\[gameplay native light\] requested=([01]) pending=(-?[0-9]+);', text)
    if native_light:
        result['native_light'] = dict(zip(('requested','pending'), map(int, native_light[-1])))
    native_light_work = re.findall(r'^\[native light\] (.*)$', text, re.M)
    if native_light_work:
        result['native_light_work'] = {key: int(value) for key, value in re.findall(r'([a-z_]+)=(\d+)', native_light_work[-1])}
    pixel_uniforms = re.findall(r'\[gameplay pixel uniforms\] requested=([01]) pending=(-?[0-9]+);', text)
    if pixel_uniforms:
        result['pixel_uniforms'] = dict(zip(('requested','pending'), map(int, pixel_uniforms[-1])))
    pixel_uniform_work = re.findall(r'^\[pixel uniforms\] (.*)$', text, re.M)
    if pixel_uniform_work:
        result['pixel_uniform_work'] = {key: int(value) for key, value in re.findall(r'([a-z0-9_]+)=(\d+)', pixel_uniform_work[-1])}
    material_work = re.findall(r'^\[material control\] (.*)$', text, re.M)
    if material_work:
        result['material_control_work'] = {key: int(value) for key, value in re.findall(r'([a-z_]+)=(\d+)', material_work[-1])}
        result['material_control_scope'] = re.findall(r'scope=([^ ]+)', material_work[-1])[-1:]
        result['material_control_reasons'] = {name: int(value) for name, value in
            re.findall(r'^\[material control reason\] name=(\w+) count=(\d+)', text, re.M)}
    result['banks'] = re.findall(r'\[gameplay bank\] ([^\n]+)',text)
    result['bindings'] = [{'handle':int(handle),'accepted_draws':int(count)} for handle,count in re.findall(r'\[gameplay binding\] handle=(\d+) accepted-draws=(\d+)',text)]
    result['resource_summary'] = re.findall(r'\[gameplay resources\] ([^\n]+)',text)
    support = re.findall(r'\[gameplay resources\] supported=([01])', text)
    if support:
        result['resource_inventory_supported'] = support[-1] == '1'
    tracking = re.findall(r'\[gameplay bindings\] tracking=([01])', text)
    if tracking:
        result['resource_tracking'] = tracking[-1] == '1'
    process = re.findall(r'\[gameplay process memory\] known=([01]) used=(\d+) limit=(\d+) bytes', text)
    if process:
        known, used, limit = process[-1]
        result['process_memory'] = {'known': known == '1', 'used_bytes': int(used) if known == '1' else None, 'limit_bytes': int(limit) if known == '1' else None}

    result['control_plane'] = re.findall(r'\[gameplay control plane\] ([^\n]+)',text)
    control_ui = re.findall(r'\[gameplay diagnostic\] control-ui=([01]);', text)
    if control_ui:
        result['control_ui_visible'] = control_ui[-1] == '1'
    wireframe = re.findall(r'\[gameplay diagnostic\] wireframe=([012]);', text)
    if wireframe:
        result['wireframe_mode'] = int(wireframe[-1])
    manager = re.findall(r'\[gameplay manager inputs\] lazy=([01]) reference-worlds=(\d+);', text)
    if manager:
        result['manager_inputs_lazy'] = manager[-1][0] == '1'
        result['manager_reference_worlds'] = int(manager[-1][1])
    surfaces = re.findall(r'\[gameplay surface batches\] enabled=([01]) cpu-fast=([01]) validate=([01]) native=([01]);', text)
    if surfaces:
        result['surface_paths'] = dict(zip(SURFACE_CONTROLS, (word == '1' for word in surfaces[-1])))
    selection = re.findall(r'\[gameplay surface selection\] min-records=(\d+);', text)
    if selection:
        result['surface_min_records'] = int(selection[-1])
    surface_work = re.findall(r'\[gameplay surface work\] runs=(\d+) records=(\d+) native=(\d+) reference=(\d+) splits=(\d+) cpu-draws-skipped=(\d+) cpu-worlds-skipped=(\d+) checks=(\d+);', text)
    if surface_work:
        result['surface_cumulative_totals'] = dict(zip(('runs', 'records', 'native', 'reference', 'splits',
            'original_shader_material_pairs_skipped', 'full_world_updates_skipped', 'state_checks'), map(int, surface_work[-1])))
    indices = re.findall(r'\[gameplay surface indices\] compact=([01]) cache=([01]) hits=(\d+) checks=(\d+) encoded-words-skipped=(\d+);', text)
    if indices:
        packed, cached, hits, checks, skipped = indices[-1]
        result['surface_index_paths'] = dict(zip(INDEX_CONTROLS, (packed == '1', cached == '1')))
        result['surface_index_cumulative_totals'] = dict(zip(('cache_hits', 'full_checks', 'encoded_words_skipped'), map(int, (hits, checks, skipped))))
    return result


def validate_report(report, command):
    if not report['report_received'] or (not report.get('work_totals') and report.get('work_counters_enabled') is not False) or not report.get('generations'):
        raise RuntimeError('No complete matching diagnostic report; wrong build, dropped log or inactive session')
    _, mode, samples, warmup = report['generations'][-1]
    if int(mode) not in (16, 18) or int(warmup) or not int(samples):
        raise RuntimeError('Gameplay report has no warmed race observations; extend warmup or enter a race')
    states = {row['key']: row['state'] for row in report['features']}
    if set(states) != set(FEATURES):
        raise RuntimeError('Diagnostic feature inventory is incomplete')
    if command in ('diag all on', 'diag minimal', 'diag bare'):
        expected = 'enabled' if command == 'diag all on' else 'disabled'
        if any(state != expected for state in states.values()):
            raise RuntimeError('Applied feature states do not match requested preset')
        if command == 'diag all on' and 'course_passes' in report and report['course_passes'] != {'enabled_mask': 15, 'requested_mask': 15}:
            raise RuntimeError('All On did not restore every course sub-pass')
    elif command == 'diag gpu off':
        if states['gpu-draws'] != 'disabled':
            raise RuntimeError('GPU draw suppression was not applied')
    elif command.startswith('diag ') and command.endswith((' on', ' off')):
        feature, state = command[5:].rsplit(' ', 1)
        if feature in FEATURES and states[feature] != ('enabled' if state == 'on' else 'disabled'):
            raise RuntimeError('Applied feature state does not match request')
        if feature == 'control-ui' and report.get('control_ui_visible') != (state == 'on'):
            raise RuntimeError('Applied control-UI state does not match request')
        if feature == 'counters' and report.get('work_counters_enabled') != (state == 'on'):
            raise RuntimeError('Applied work-counter state does not match request')
        if feature == 'timing' and report.get('group_timing_enabled') != (state == 'on'):
            raise RuntimeError('Applied group-timing state does not match request')
        if feature == 'prepared-recipes' and report.get('prepared_original_recipes', {}).get('enabled') != int(state == 'on'):
            raise RuntimeError('Applied original draw recipe state does not match request')
        if feature == 'world-depth' and (report.get('world_depth', {}).get('supported') != 1 or report.get('world_depth', {}).get('enabled') != int(state == 'on')):
            raise RuntimeError('Applied world-depth state is absent, unsupported or differs from request')
        if feature == 'flat-nodes' and report.get('flat_nodes', {}).get('enabled') != int(state == 'on'):
            raise RuntimeError('Applied static node preparation state is absent or differs from request')
        if feature == 'material-control' and report.get('material_control', {}).get('enabled') != int(state == 'on'):
            raise RuntimeError('Applied direct material control state is absent or differs from request')
        if feature == 'identity-centres' and report.get('identity_centres', {}).get('enabled') != int(state == 'on'):
            raise RuntimeError('Applied identity-world coordinate state is absent or differs from request')
        if feature == 'native-light' and report.get('native_light', {}).get('requested') != int(state == 'on'):
            raise RuntimeError('Applied native-light request is absent or differs from request; support and accepted work remain separate')
        if feature == 'pixel-uniforms' and report.get('pixel_uniforms', {}).get('requested') != int(state == 'on'):
            raise RuntimeError('Applied pixel-uniform request is absent or differs from request; actual refreshes remain separate')
        if feature in COURSE_PASS_CONTROLS:
            course = report.get('course_passes', {})
            if course.get('enabled_mask') != course.get('requested_mask') or 'enabled_mask' not in course:
                raise RuntimeError('Applied course pass mask is absent or pending')
            if bool(course['enabled_mask'] & COURSE_PASS_CONTROLS[feature]) != (state == 'on'):
                raise RuntimeError('Applied course sub-pass differs from request')
        if feature == 'cpu-inputs' and report.get('manager_inputs_lazy') != (state == 'on'):
            raise RuntimeError('Applied manager input-preparation state does not match request')
        if feature in SURFACE_CONTROLS and report.get('surface_paths', {}).get(feature) != (state == 'on'):
            raise RuntimeError('Applied surface path does not match request')
        if feature in INDEX_CONTROLS and report.get('surface_index_paths', {}).get(feature) != (state == 'on'):
            raise RuntimeError('Applied index path does not match request')
    if command == 'diag bare' and report.get('control_ui_visible') is not False:
        raise RuntimeError('Bare preset did not suppress control graphics')
    if command.startswith('diag surface-min '):
        if command not in tuple(f'diag surface-min {value}' for value in SURFACE_MIN_RECORDS):
            raise RuntimeError('Unsupported minimum surface record count')
        if report.get('surface_min_records') != int(command.rsplit(' ', 1)[1]):
            raise RuntimeError('Applied minimum surface record count does not match request')
    if command.startswith('diag wireframe '):
        expected = ('off', 'visible', 'all').index(command.rsplit(' ', 1)[1])
        if report.get('wireframe_mode') != expected:
            raise RuntimeError('Applied wireframe mode does not match request')


class Session:
    def __init__(self, connection, raw):
        self.connection = connection
        self.raw = raw
        self.events = []
        self.started = time.monotonic()

    def __enter__(self):
        return self

    def __exit__(self, exception_type, exception, traceback):
        try:
            if any(row['command'].startswith('diag prepared-recipes ') for row in self.events):
                self.send('diag prepared-recipes off')
            if any(row['command'].startswith('diag world-depth ') for row in self.events):
                self.send('diag world-depth off')
            if any(row['command'].startswith('diag flat-nodes ') for row in self.events):
                self.send('diag flat-nodes off')
            if any(row['command'].startswith('diag material-control ') for row in self.events):
                self.send('diag material-control off')
            if any(row['command'].startswith('diag identity-centres ') for row in self.events):
                self.send('diag identity-centres off')
            if any(row['command'].startswith('diag native-light ') for row in self.events):
                self.send('diag native-light off')
            if any(row['command'].startswith('diag pixel-uniforms ') for row in self.events):
                self.send('diag pixel-uniforms off')
            self.send('diag all on')
            self.send('diag counters off')
            self.send('diag timing off')
            self.send('diag attribution off')
            self.send('diag tracking off')
            self.send('audit off')
            self.read(0.3)
        except OSError:
            print('Connection lost; restore All on with Minus + A in the floating inspector or restart the process.', flush=True)
        return False

    def send(self, command):
        assert valid_command(command) or command in ('audit status', 'audit off', 'audit cpu', 'audit gpu', 'audit both')
        self.connection.sendall(command.encode('ascii') + b'\n')
        self.events.append({'elapsed_seconds': time.monotonic() - self.started, 'command': command})
        self.raw.write(f'\n[collector command] {command}\n'.encode())
        self.raw.flush()

    def read(self, seconds):
        deadline = time.monotonic() + seconds
        data = bytearray()
        while time.monotonic() < deadline:
            self.connection.settimeout(min(0.5, max(0.01, deadline - time.monotonic())))
            try:
                chunk = self.connection.recv(65536)
            except socket.timeout:
                continue
            if not chunk:
                raise ConnectionError('Game log disconnected; experiment incomplete')
            data.extend(chunk)
            self.raw.write(chunk)
            self.raw.flush()
        return data.decode('utf-8', errors='replace')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host', required=True, help='Console address; no embedded installation or address')
    parser.add_argument('--port', type=int, default=28771)
    parser.add_argument('--output', type=Path, required=True, help='New evidence directory')
    parser.add_argument('--binary-sha256', required=True)
    parser.add_argument('--scene', required=True, help='Recorded course/camera/pause/options/clocks identity')
    parser.add_argument('--command', default='diag report')
    parser.add_argument('--ablate', help='Comma-separated features; baseline/off/baseline per feature')
    parser.add_argument('--warmup', type=float, default=3.0)
    parser.add_argument('--seconds', type=float, default=12.0)
    parser.add_argument('--profile', choices=('off', 'cpu', 'gpu', 'both'), default='off')
    parser.add_argument('--group-timing', action='store_true', help='Explicitly collect inclusive CPU scope timings; adds per-scope clock work')
    parser.add_argument('--count-seconds', type=float, default=0, help='Separate work-count window after each ordinary timing window; 0 disables it')
    parser.add_argument('--moving-scene', action='store_true', help='Record changing views without treating them as a fixed-camera comparison')
    args = parser.parse_args()
    if not re.fullmatch(r'[0-9a-fA-F]{64}', args.binary_sha256):
        parser.error('Provide the exact diagnostic NRO SHA256')
    if args.warmup < 1 or args.seconds < 2:
        parser.error('Warmup must cover at least 60 frames; collection needs at least 2 seconds')
    if args.count_seconds and args.count_seconds < 2:
        parser.error('A separate work-count observation needs at least 2 seconds')
    features = args.ablate.split(',') if args.ablate else []
    if any(feature not in FEATURES + ('control-ui',) for feature in features) or not valid_command(args.command):
        parser.error('Unknown diagnostic feature or command')
    args.output.mkdir(parents=True, exist_ok=False)
    rows = []
    manifest = {'scope': 'Manual console scene, sequential ablation. Command-delivery timestamps are not target application acknowledgements. Raw generation/mode/mask and graphics audit lines must agree. Differences interact and are not additive.',
                'binary_sha256': args.binary_sha256.lower(), 'scene': args.scene,
                'profile': args.profile, 'hardware_results_complete': False, 'cases': rows}
    manifest['group_timing'] = args.group_timing
    manifest['work_count_window_seconds'] = args.count_seconds
    session = None
    try:
        with socket.create_connection((args.host, args.port), timeout=3) as connection, (args.output / 'raw.log').open('wb') as raw, Session(connection, raw) as session:
            session.send('audit ' + args.profile)
            session.send('diag counters off')
            session.send('diag timing ' + ('on' if args.group_timing else 'off'))
            session.send('diag attribution off')
            session.send('diag tracking off')
            session.read(0.5)
            session.send('audit status')
            session.read(0.5)
            cases = [('manual', args.command)]
            if features:
                cases = []
                for feature in features:
                    cases.extend([(feature + '-baseline-before', 'diag all on'),
                                  (feature + '-off', f'diag {feature} off'),
                                  (feature + '-baseline-after', 'diag all on')])
            for label, command in cases:
                # Reapply a clean state before each case. Force a new mask
                # transition even for repeated baseline windows, excluding waits.
                session.send('diag all on')
                session.read(0.2)
                session.send(command)
                session.send('diag reset')
                session.read(args.warmup)
                session.read(args.seconds)
                session.send('diag report')
                evidence = session.read(2.0)
                row = {'case': label, 'command': command, **parse_report(evidence)}
                rows.append(row)
                print(label, json.dumps(row), flush=True)
                validate_report(row, command)
                if args.count_seconds:
                    # Count collection is separate: its observed frame times
                    # never replace the ordinary timing observation above.
                    session.send('diag timing off')
                    session.send('diag counters on')
                    session.send('diag reset')
                    session.read(args.warmup)
                    session.read(args.count_seconds)
                    session.send('diag report')
                    counts = parse_report(session.read(2.0))
                    validate_report(counts, 'diag counters on')
                    if not command.startswith(('diag timing ', 'diag counters ')):
                        validate_report(counts, command)
                    if not args.moving_scene and counts.get('scene_signature') != row.get('scene_signature'):
                        raise RuntimeError('Scene changed between timing and work-count observations')
                    row['work_count_observation'] = counts
                    session.send('diag counters off')
                    session.send('diag timing ' + ('on' if args.group_timing else 'off'))
                if features and not args.moving_scene and (not row.get('scene_signature') or row.get('scene_signature') != rows[0].get('scene_signature')):
                    raise RuntimeError('Scene/camera/settings changed; retain this run as incomplete and repeat on a fixed paused view')
            manifest['hardware_results_complete'] = True
    finally:
        if session:
            manifest['commands'] = session.events
        for path in args.output.glob('*.log'):
            manifest.setdefault('evidence', []).append({'path': str(path.resolve()), 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
        (args.output / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')


if __name__ == '__main__':
    main()
