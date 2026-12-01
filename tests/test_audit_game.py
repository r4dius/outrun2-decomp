"""The project-wide audit must never equate absent evidence with a match."""
import importlib.util
import sys
from pathlib import Path
import unittest
tools=Path(__file__).resolve().parents[1]/'tools';sys.path.insert(0,str(tools))
spec=importlib.util.spec_from_file_location('audit_game',tools/'audit_game.py')
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)
class Evidence(unittest.TestCase):
 def test_result_rows_schema(self):self.assertEqual(audit.original_evidence(0,{'results':[{'cases':3,'mismatch':0},{'cases':2,'mismatch':0}],'total_mismatching_cases':0}),'passed')
 def test_result_rows_need_work(self):self.assertEqual(audit.original_evidence(0,{'results':[],'total_mismatching_cases':0}),'unverified')
 def test_contradictory_totals(self):self.assertEqual(audit.original_evidence(0,{'results':[{'cases':3,'mismatch':1}],'total_mismatching_cases':0}),'unverified')
 def test_result_row_needs_comparison_count(self):self.assertEqual(audit.original_evidence(0,{'results':[{'mismatch':0}],'total_mismatching_cases':0}),'unverified')
 def test_component_mismatches(self):self.assertEqual(audit.original_evidence(1,{'total_cases':2,'total_mismatching_cases':4}),'failed')
 def test_mode_detector_needs_actual_divergence(self):
  self.assertFalse(audit.mode_detector_proved(1,None))
  self.assertFalse(audit.mode_detector_proved(139,{'total_cases':1,'total_mismatching_cases':1}))
  self.assertFalse(audit.mode_detector_proved(1,{'total_cases':1,'total_mismatching_cases':0}))
 def test_mode_detector_accepts_control(self):
  v={'total_cases':4,'total_mismatching_cases':2,'first_divergence':{'scope':'mode_state'},'scope':{'original_text_restored':True,'retained_state':True},'mode_count':37,'ordered_mode_pairs':1369}
  self.assertTrue(audit.mode_detector_proved(1,v))
  v['first_divergence']['scope']='some_other_failure';self.assertFalse(audit.mode_detector_proved(1,v))
  v['first_divergence']=None;self.assertFalse(audit.mode_detector_proved(1,v))
 def test_frontend_cases_schema(self):self.assertEqual(audit.original_evidence(0,{'cases':388,'total_mismatching_cases':0}),'passed')
 def test_observations_require_native_comparisons(self):
  self.assertEqual(audit.original_evidence(0,{'observations':[{'eax':7}],'total_mismatching_cases':0}),'unverified')
  self.assertEqual(audit.original_evidence(0,{'observations':[{'native_match':True}],'total_mismatching_cases':0}),'passed')
  self.assertEqual(audit.original_evidence(1,{'observations':[{'native_match':False}],'total_mismatching_cases':1}),'failed')
  self.assertEqual(audit.original_evidence(0,{'observations':[{'native_match':False}],'total_mismatching_cases':0}),'unverified')
 def test_absent_report(self):self.assertEqual(audit.original_evidence(0,None),'unverified')
 def test_empty_execution(self):self.assertEqual(audit.original_evidence(0,{'total_cases':0,'total_mismatching_cases':0}),'unverified')
 def test_malformed_counts(self):
  for n,m in [(True,0),(1,True),(-1,0),(1,-1),('1',0),(1,None)]:
   self.assertEqual(audit.original_evidence(0,{'total_cases':n,'total_mismatching_cases':m}),'unverified')
 def test_signal_is_not_match(self):self.assertEqual(audit.original_evidence(-11,{'total_cases':1,'total_mismatching_cases':0}),'failed')
 def test_mismatch_is_failure(self):self.assertEqual(audit.original_evidence(1,{'total_cases':4,'total_mismatching_cases':1}),'failed')
 def test_nonzero_exit_is_failure(self):self.assertEqual(audit.original_evidence(1,{'total_cases':4,'total_mismatching_cases':0}),'failed')
 def test_nonempty_match(self):self.assertEqual(audit.original_evidence(0,{'total_cases':4,'total_mismatching_cases':0}),'passed')
if __name__=='__main__':unittest.main()
