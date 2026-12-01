"""Audit claims require real evidence; a broken detector cannot pass itself."""
import importlib.util
from pathlib import Path
import tempfile
import unittest
source=Path(__file__).resolve().parents[1]/'tools'/'audit_runtime.py'
spec=importlib.util.spec_from_file_location('audit_runtime',source)
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)
class AuditEvidence(unittest.TestCase):
 def test_no_checks_is_not_success(self):self.assertEqual(audit.aggregate_status([],[]),'incomplete')
 def test_open_gaps_fail(self):self.assertEqual(audit.aggregate_status([{'status':'failed'}],[]),'issues_found')
 def test_skipped_case_is_not_success(self):self.assertEqual(audit.aggregate_status([{'status':'unverified'}],[]),'incomplete')
 def test_source_change_invalidates_results(self):self.assertEqual(audit.aggregate_status([{'status':'passed'}],['car.cpp']),'stale_sources')
 def test_compiler_failure_is_not_detector_success(self):self.assertFalse(audit.detector_proved(1,None))
 def test_empty_comparison_is_not_detector_success(self):self.assertFalse(audit.detector_proved(1,{'total_cases':0,'total_mismatching_cases':1,'first_divergence':{}}))
 def test_detector_needs_actual_mismatch(self):self.assertFalse(audit.detector_proved(0,{'total_cases':4,'total_mismatching_cases':0,'first_divergence':None}))
 def test_known_discrepancy_is_detector_success(self):self.assertTrue(audit.detector_proved(1,{'total_cases':4,'total_mismatching_cases':1,'first_divergence':{'scope':'provider_800AAC'}}))
 def test_empty_reference_report_cannot_pass(self):self.assertFalse(audit.chain_proved(0,{'total_mismatching_cases':0}))
 def test_reference_requires_connected_runtime(self):self.assertFalse(audit.chain_proved(0,{'total_cases':96,'total_mismatching_cases':0,'physics_steps':32,'request_transitions':2,'scope':{'game_service_stubs':5}}))
 def test_missing_and_skipped_cases_are_unverified(self):
  with tempfile.TemporaryDirectory() as directory:
   p=Path(directory)/'cases.xml';p.write_text('<testsuite><testcase name="ok"/><testcase name="skip"><skipped/></testcase><testcase name="bad"><failure/></testcase></testsuite>')
   self.assertEqual(audit.test_evidence(p,['ok','skip','bad','absent']),{'ok':'passed','skip':'unverified','bad':'failed','absent':'unverified'})
if __name__=='__main__':unittest.main()
