"""Control data are part of the source state used to validate a test campaign."""
from pathlib import Path
import hashlib,sys,tempfile,unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from audit_runtime import source_manifest
class Controls(unittest.TestCase):
 def setUp(self):
  self.temp=tempfile.TemporaryDirectory();self.root=Path(self.temp.name);(self.root/'CMakeLists.txt').write_text('project(fixture)');(self.root/'tools').mkdir();(self.root/'tests').mkdir()
 def tearDown(self):self.temp.cleanup()
 def test_tool_control_json_included(self):
  p=self.root/'tools/rules.json';p.write_text('{"rule":1}');self.assertEqual(source_manifest(self.root)['tools/rules.json'],hashlib.sha256(p.read_bytes()).hexdigest())
 def test_json_mutation_changes_campaign_manifest(self):
  p=self.root/'tools/rules.json';p.write_text('{"rule":1}');a=source_manifest(self.root);p.write_text('{"rule":2}');self.assertNotEqual(a,source_manifest(self.root))
 def test_test_fixture_json_creation_and_removal_detected(self):
  a=source_manifest(self.root);p=self.root/'tests/fixture.json';p.write_text('{}');self.assertNotEqual(a,source_manifest(self.root));p.unlink();self.assertEqual(a,source_manifest(self.root))
 def test_private_work_reports_are_not_source_inputs(self):
  a=source_manifest(self.root);p=self.root/'work';p.mkdir();(p/'report.json').write_text('{}');self.assertEqual(a,source_manifest(self.root))
 def test_binary_and_pycache_excluded(self):
  a=source_manifest(self.root);(self.root/'tools/output.bin').write_bytes(b'abc');p=self.root/'tools/__pycache__';p.mkdir();(p/'temporary.json').write_text('{}');self.assertEqual(a,source_manifest(self.root))
if __name__=='__main__':unittest.main()
