"""Check command and evidence handling without a console connection."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location('diagnostic_cli', ROOT / 'tools/gameplay_diagnostics.py')
CLI = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CLI)


class DiagnosticCollectorTests(unittest.TestCase):
    def test_registered_commands(self):
        for feature in CLI.FEATURES:
            for state in ('on', 'off'):
                self.assertTrue(CLI.valid_command(f'diag {feature} {state}'))
        for command in CLI.PRESETS:
            self.assertTrue(CLI.valid_command(command))
        self.assertTrue(CLI.valid_command('diag solo world'))
        self.assertTrue(CLI.valid_command('diag solo player-update'))
        self.assertFalse(CLI.valid_command('diag solo gpu-draws'))

    def test_reject_unknown_or_multiple_commands(self):
        for command in ('diag everything off', 'diag world off\ndiag minimal', 'diag solo render', 'capture', 'audit cpu'):
            self.assertFalse(CLI.valid_command(command))

    def test_surface_minimum_commands_are_strict(self):
        for value in (4, 8, 16):
            self.assertTrue(CLI.valid_command(f'diag surface-min {value}'))
        for suffix in ('0', '3', '5', '32', '-4', '+4', '04', '4 ', '4 extra', '4\ndiag all on', '', '4294967296'):
            self.assertFalse(CLI.valid_command(f'diag surface-min {suffix}'))

    def test_truncated_reports_are_incomplete(self):
        self.assertFalse(CLI.parse_report('[gameplay diagnostic] generation=5')['report_received'])

    def test_recipe_request_and_actual_consumption_are_distinct(self):
        text = '[gameplay diagnostic] generation=8 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; CPU scopes disabled\n'
        text += '[prepared recipes] enabled=1 runs=17 draws=68 queued_runs=18 queued_draws=72 failed_packets=0 failed_draws=0; cumulative transport events\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=8 mode=16\n'
        report = CLI.parse_report(text)
        self.assertTrue(CLI.valid_command('diag prepared-recipes on'))
        CLI.validate_report(report, 'diag prepared-recipes on')
        self.assertEqual(report['prepared_original_recipes']['runs'], 17)
        self.assertEqual(report['prepared_original_recipes']['queued_runs'], 18)
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag prepared-recipes off')
        report['prepared_original_recipes']['runs'] = 0
        CLI.validate_report(report, 'diag prepared-recipes on')
        del report['prepared_original_recipes']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag prepared-recipes on')
        self.assertNotIn('prepared_original_recipes', CLI.parse_report(text + '[gameplay diagnostic] generation=9 mode=16 samples=0 warmup=60\n'))

    def test_world_depth_acknowledgement_is_backend_specific(self):
        text = '[gameplay diagnostic] generation=3 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; scopes disabled\n'
        text += '[gameplay world depth] supported=1 enabled=1 pending=-1; backend selection is separate\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=3 mode=16\n'
        report = CLI.parse_report(text)
        CLI.validate_report(report, 'diag world-depth on')
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag world-depth off')
        for field in ('supported', 'enabled'):
            altered = dict(report, world_depth=dict(report['world_depth']))
            altered['world_depth'][field] = 0
            with self.assertRaises(RuntimeError):
                CLI.validate_report(altered, 'diag world-depth on')
        self.assertNotIn('world_depth', CLI.parse_report(text+'[gameplay diagnostic] generation=4 mode=16 samples=0 warmup=60\n'))

    def test_flat_node_request_requires_observed_state(self):
        text = '[gameplay diagnostic] generation=3 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; scopes disabled\n'
        text += '[gameplay flat nodes] enabled=1 pending=-1; construction coverage is separate\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=3 mode=16\n'
        report = CLI.parse_report(text)
        self.assertTrue(CLI.valid_command('diag flat-nodes on'))
        CLI.validate_report(report, 'diag flat-nodes on')
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag flat-nodes off')
        report['flat_nodes']['enabled'] = 0
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag flat-nodes on')
        self.assertNotIn('flat_nodes', CLI.parse_report(text+'[gameplay diagnostic] generation=4 mode=16 samples=0 warmup=60\n'))

    def test_observed_frame_counter_continues_after_ring_is_full(self):
        def report(frames):
            return CLI.parse_report('[gameplay diagnostic] generation=5 mode=16 samples=600 warmup=0\n'
                f'[gameplay diagnostic] timing=0 counters=0 observed-frames={frames}; scopes disabled\n'
                '[gameplay report end] generation=5 mode=16\n')
        before, after = report(1000), report(2500)
        self.assertEqual(before['generations'], after['generations'])
        self.assertEqual(after['observed_frames']-before['observed_frames'], 1500)

    def test_native_light_request_is_distinct_from_support(self):
        text = '[gameplay diagnostic] generation=3 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; scopes disabled\n'
        text += '[gameplay native light] requested=1 pending=1; actual execution is separate\n'
        text += '[native light] supported=0 requested=1 enabled=0 flushes=0 attempts=0 accepted=0 fallbacks=0 unavailable_flushes=41\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=3 mode=16\n'
        report = CLI.parse_report(text)
        self.assertTrue(CLI.valid_command('diag native-light on'))
        CLI.validate_report(report, 'diag native-light on')
        self.assertEqual(report['native_light_work']['supported'], 0)
        self.assertEqual(report['native_light_work']['accepted'], 0)
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag native-light off')
        del report['native_light']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag native-light on')
        self.assertNotIn('native_light', CLI.parse_report(text+'[gameplay diagnostic] generation=4 mode=16 samples=0 warmup=60\n'))

    def test_pixel_uniform_request_does_not_imply_accepted_refreshes(self):
        text = '[gameplay diagnostic] generation=3 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; scopes disabled\n'
        text += '[gameplay pixel uniforms] requested=1 pending=1; actual refreshes are separate\n'
        text += '[pixel uniforms] supported=1 requested=1 master=1 used_refreshes=0 pc7_refreshes=0 full_refreshes=2 metadata_accepted=0 tail_bytes_omitted=0 constant_bytes_omitted=0\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=3 mode=16\n'
        report = CLI.parse_report(text)
        self.assertTrue(CLI.valid_command('diag pixel-uniforms on'))
        CLI.validate_report(report, 'diag pixel-uniforms on')
        self.assertEqual(report['pixel_uniform_work']['used_refreshes'], 0)
        self.assertEqual(report['pixel_uniform_work']['pc7_refreshes'], 0)
        self.assertEqual(report['pixel_uniform_work']['full_refreshes'], 2)
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag pixel-uniforms off')
        del report['pixel_uniforms']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag pixel-uniforms on')
        self.assertNotIn('pixel_uniform_work', CLI.parse_report(text+'[gameplay diagnostic] generation=4 mode=16 samples=0 warmup=60\n'))

    def test_identity_centres_requires_observed_state(self):
        text = '[gameplay diagnostic] generation=3 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; scopes disabled\n'
        text += '[gameplay identity centres] enabled=1 pending=1; actual execution is separate\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=3 mode=16\n'
        report = CLI.parse_report(text)
        self.assertTrue(CLI.valid_command('diag identity-centres on'))
        CLI.validate_report(report, 'diag identity-centres on')
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag identity-centres off')
        del report['identity_centres']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag identity-centres on')
        self.assertNotIn('identity_centres', CLI.parse_report(text+'[gameplay diagnostic] generation=4 mode=16 samples=0 warmup=60\n'))

    def test_material_control_requires_observed_state(self):
        text = '[gameplay diagnostic] generation=3 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; scopes disabled\n'
        text += '[gameplay material control] enabled=1 pending=-1; direct kernel coverage is separate\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=3 mode=16\n'
        report = CLI.parse_report(text)
        self.assertTrue(CLI.valid_command('diag material-control on'))
        CLI.validate_report(report, 'diag material-control on')
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag material-control off')
        del report['material_control']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag material-control on')
        self.assertNotIn('material_control', CLI.parse_report(text+'[gameplay diagnostic] generation=4 mode=16 samples=0 warmup=60\n'))

    def test_course_subpasses_require_matching_applied_mask(self):
        text = '[gameplay diagnostic] generation=3 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; scopes disabled\n'
        text += '[gameplay course passes] enabled-mask=7 requested-mask=7; race only\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=3 mode=16\n'
        report = CLI.parse_report(text)
        CLI.validate_report(report, 'diag course-headlights off')
        for name in ('course-rain','course-sun','course-shadow'):
            CLI.validate_report(report, f'diag {name} on')
        for command in ('diag course-headlights on','diag all on'):
            with self.assertRaises(RuntimeError):
                CLI.validate_report(report, command)
        report['course_passes']['requested_mask'] = 15
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag course-headlights off')
        self.assertNotIn('course_passes', CLI.parse_report(text+'[gameplay diagnostic] generation=4 mode=16 samples=0 warmup=60\n'))

    def test_wrong_generation_end_is_incomplete(self):
        self.assertFalse(CLI.parse_report('[gameplay diagnostic] generation=5 mode=18 samples=600 warmup=0\n[gameplay report end] generation=4 mode=18')['report_received'])

    def test_warmup_and_applied_states(self):
        report = {'report_received': True, 'work_totals': {'draws': 0},
                  'generations': [('5', '18', '600', '0')],
                  'features': [{'key': key, 'state': 'enabled'} for key in CLI.FEATURES]}
        CLI.validate_report(report, 'diag all on')
        report['wireframe_mode'] = 2
        CLI.validate_report(report, 'diag wireframe all')
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag wireframe visible')
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag minimal')
        report['generations'] = [('5', '18', '0', '40')]
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag all on')

    def test_complete_report_facts(self):
        text = '''[gameplay diagnostic] generation=5 mode=18 samples=600 warmup=0
[gameplay diagnostic] frame p50=16.667 p95=17.100 p99=19.300 max=20.500 ms
[gameplay diagnostic] wireframe=2; 0 solid, 1 visible edges, 2 all resident draw sources
[gameplay scene] camera=0011223344556677 mode=18 models=0
[gameplay work] nodes=200 outside=100 queued=80 queue-full=0 draws=0 primitives=0 suppressed-draws=60
[gameplay feature] world=disabled skipped=300 cpu-ms=0.000 calls=0
[gameplay resource] handle=42 kind=5 refs=1 parent=0 size=64x64 levels=1 host=1024 payload=1024 retiring=0
[gameplay binding] handle=42 accepted-draws=10
[gameplay resources] supported=1 objects=3
[gameplay process memory] known=1 used=8192 limit=65536 bytes
[gameplay report end] generation=5 mode=18
'''
        report = CLI.parse_report(text)
        self.assertTrue(report['report_received'])
        self.assertEqual(report['frame_elapsed_ms']['p99'], 19.3)
        self.assertEqual(report['work_totals']['suppressed_draws'], 60)
        self.assertEqual(report['generations'], [('5', '18', '600', '0')])
        self.assertEqual(report['scene_signature'], 'camera=0011223344556677 mode=18 models=0')
        self.assertEqual(report['features'][0]['state'],'disabled')
        self.assertEqual(report['resources'][0]['payload_bytes'],1024)
        self.assertEqual(report['bindings'][0]['accepted_draws'],10)
        self.assertTrue(report['resource_inventory_supported'])
        self.assertEqual(report['process_memory']['used_bytes'],8192)
        self.assertEqual(report['wireframe_mode'],2)

    def test_disabled_observations_are_explicitly_unavailable(self):
        text = '[gameplay diagnostic] generation=7 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; CPU scopes disabled\n'
        text += '[gameplay manager inputs] lazy=1 reference-worlds=91; reference only restores eager input construction\n'
        text += '[gameplay work] Disabled; enable diag counters on to collect work counts\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=7 mode=16\n'
        report = CLI.parse_report(text)
        CLI.validate_report(report, 'diag all on')
        CLI.validate_report(report, 'diag counters off')
        CLI.validate_report(report, 'diag timing off')
        CLI.validate_report(report, 'diag cpu-inputs on')
        self.assertEqual(report['manager_reference_worlds'],91)
        self.assertFalse(report['work_counters_enabled'])
        self.assertFalse(report['group_timing_enabled'])
        self.assertNotIn('work_totals', report)
        self.assertTrue(all(row['skipped'] is None and row['cpu_ms'] is None and row['calls'] is None for row in report['features']))
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag counters on')
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag timing on')
        del report['work_counters_enabled']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag all on')

    def test_work_and_timing_are_independently_observed(self):
        text = '[gameplay diagnostic] generation=8 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=1 observed-frames=151; CPU scopes disabled\n'
        text += '[gameplay work] nodes=200 outside=100 queued=80 queue-full=0 draws=80 primitives=900 suppressed-draws=0\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=0 cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=8 mode=16\n'
        report = CLI.parse_report(text)
        CLI.validate_report(report, 'diag counters on')
        self.assertEqual(report['work_totals']['primitives'],900)
        self.assertTrue(report['work_counters_enabled'])
        self.assertIsNone(report['features'][0]['cpu_ms'])

    def test_surface_paths_require_applied_state_evidence(self):
        text = '[gameplay diagnostic] generation=8 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; CPU scopes disabled\n'
        text += '[gameplay surface batches] enabled=1 cpu-fast=0 validate=0 native=1; independent paths\n'
        text += '[gameplay surface work] runs=20 records=180 native=0 reference=20 splits=2 cpu-draws-skipped=0 cpu-worlds-skipped=0 checks=0; cumulative totals\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=8 mode=16\n'
        report = CLI.parse_report(text)
        self.assertEqual(report['surface_cumulative_totals']['reference'], 20)
        self.assertEqual(report['surface_cumulative_totals']['native'], 0)
        for feature, expected in zip(CLI.SURFACE_CONTROLS, (True, False, False, True)):
            CLI.validate_report(report, f'diag {feature} {"on" if expected else "off"}')
            with self.assertRaises(RuntimeError):
                CLI.validate_report(report, f'diag {feature} {"off" if expected else "on"}')
        del report['surface_paths']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag surface-batches on')

    def test_index_paths_need_complete_matching_state(self):
        text = '[gameplay diagnostic] generation=8 mode=16 samples=90 warmup=0\n'
        text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; CPU scopes disabled\n'
        text += '[gameplay surface indices] compact=1 cache=0 hits=32 checks=3 encoded-words-skipped=976; cumulative totals\n'
        text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
        text += '[gameplay report end] generation=8 mode=16\n'
        report = CLI.parse_report(text)
        self.assertEqual(report['surface_index_cumulative_totals'], {'cache_hits': 32, 'full_checks': 3, 'encoded_words_skipped': 976})
        for feature, enabled in zip(CLI.INDEX_CONTROLS, (True, False)):
            self.assertTrue(CLI.valid_command(f'diag {feature} on'))
            self.assertTrue(CLI.valid_command(f'diag {feature} off'))
            CLI.validate_report(report, f'diag {feature} {"on" if enabled else "off"}')
            with self.assertRaises(RuntimeError):
                CLI.validate_report(report, f'diag {feature} {"off" if enabled else "on"}')
        del report['surface_index_paths']
        with self.assertRaises(RuntimeError):
            CLI.validate_report(report, 'diag surface-index-compact on')

    def test_surface_minimum_needs_current_matching_report(self):
        for minimum in (4, 8, 16):
            text = '[gameplay diagnostic] generation=8 mode=16 samples=90 warmup=0\n'
            text += '[gameplay diagnostic] timing=0 counters=0 observed-frames=151; CPU scopes disabled\n'
            text += f'[gameplay surface selection] min-records={minimum}; shorter ordered runs retain original draws\n'
            text += ''.join(f'[gameplay feature] {key}=enabled skipped=Disabled cpu-ms=Disabled calls=Disabled\n' for key in CLI.FEATURES)
            text += '[gameplay report end] generation=8 mode=16\n'
            report = CLI.parse_report(text)
            self.assertEqual(report['surface_min_records'], minimum)
            CLI.validate_report(report, f'diag surface-min {minimum}')
            for other in (4, 8, 16, 32):
                if other != minimum:
                    with self.assertRaises(RuntimeError):
                        CLI.validate_report(report, f'diag surface-min {other}')
            del report['surface_min_records']
            with self.assertRaises(RuntimeError):
                CLI.validate_report(report, f'diag surface-min {minimum}')
            # An older generation's threshold cannot satisfy a new report.
            fresh = '[gameplay diagnostic] generation=9 mode=16 samples=90 warmup=0\n'
            self.assertNotIn('surface_min_records', CLI.parse_report(text + fresh))


if __name__ == '__main__':
    unittest.main()
