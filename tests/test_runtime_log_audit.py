#!/usr/bin/env python3
"""Recorded failure patterns must reject validation; successful counters stay valid."""
import importlib.util
from pathlib import Path
import unittest

source=Path(__file__).resolve().parents[1]/'tools'/'validate_runtime_log.py'
spec=importlib.util.spec_from_file_location('runtime_log_audit',source)
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)


class RuntimeLogAudit(unittest.TestCase):
    def test_missing_mission_binding(self):
        report=audit.inspect('  missing (first frame): 495df7@183405x5960\n')
        self.assertFalse(report['clean'])
        self.assertEqual(report['counts'],{'missing_service':1})

    def test_actual_render_and_pipeline_failures(self):
        report=audit.inspect('[error] port fault relay: draw_primitive_up: stride smaller than the FVF vertex\n'
                             '[error] [shaders] a Vulkan pipeline was built during play in 10.8 ms\n'
                             'Application exit code=3\n')
        self.assertEqual(report['counts'],{'runtime_error':3})

    def test_optional_preparation_overruns(self):
        self.assertFalse(audit.inspect('[arcade_timing] other versions made ahead 18.0 ms (2387 left)')['clean'])
        self.assertTrue(audit.inspect('[arcade_timing] other versions made ahead 2.1 ms (23 left)')['clean'])

    def test_real_runtime_holes_and_ghost_faults(self):
        self.assertFalse(audit.inspect('[service] hole: robot has no service callback')['clean'])
        self.assertFalse(audit.inspect('ghosts display_faults=1')['clean'])
        self.assertTrue(audit.inspect('ghosts display_faults=0')['clean'])

    def test_start_scene_stall_is_not_clean(self):
        report=audit.inspect('[765] [stall] not ported: START scene fault 735A00 (mode 13, the owner waits here)')
        self.assertFalse(report['clean']);self.assertEqual(report['counts'],{'stalled_gameplay':1})

    def test_no_progress_is_not_clean(self):
        self.assertFalse(audit.inspect('[stall] no progress for 600 frames')['clean'])

    def test_latched_course_root_fault_is_not_clean(self):
        report=audit.inspect('[port fault] race_traffic_runtime.cpp:950: PC address 0x780110 is not mapped\n'
                             'race traffic latched: unmapped PC address: 0x780110\n')
        self.assertFalse(report['clean'])
        self.assertEqual(report['counts'],{'port_fault':2})

    def test_original_error_and_missing_observation_are_not_clean(self):
        for text in ('[original fault] entry 467960 frame 4964: ghost module: PC service not ported',
                     '[audit snapshot error] cannot open ghost snapshot'):
            self.assertFalse(audit.inspect(text)['clean'])

    def test_zero_counters_are_not_errors(self):
        self.assertTrue(audit.inspect('  missing (first frame):\n'
                                    'cars draw_faults=0 texture_swaps_not_applied=0 unmapped=0 failed=0\n'
                                    'Application exit code=0\n')['clean'])


if __name__=='__main__':unittest.main()
