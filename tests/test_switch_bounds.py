"""Reaching-definition controls for original register-bounded jump tables."""
import importlib.util,sys,unittest
from pathlib import Path
from types import SimpleNamespace
p=Path(__file__).resolve().parents[1]/'tools/x86tr/translate.py'
spec=importlib.util.spec_from_file_location('switch_translator',p);tr=importlib.util.module_from_spec(spec);spec.loader.exec_module(tr)

def function(rows):
    fn=tr.Fn.__new__(tr.Fn);fn.entry=0
    fn.body={a:SimpleNamespace(mn=mn,ops=ops,n=1) for a,mn,ops in rows}
    return fn

class Bounds(unittest.TestCase):
    def test_returning_branch_does_not_clobber_other_path(self):
        fn=function([(0,'mov',['edi','0x4']),(1,'cmp',['eax','0x0']),(2,'je',['0x6']),(3,'pop',['edi']),(4,'ret',[]),(6,'cmp',['eax','edi']),(7,'ja',['0xa']),(8,'jmp',['DWORD PTR [eax*4+0x1000]']),(10,'ret',[])])
        self.assertEqual(fn.find_bound(sorted(fn.body),sorted(fn.body).index(8),'eax'),4)
    def test_ambiguous_merge_is_rejected(self):
        fn=function([(0,'je',['0x4']),(1,'mov',['edi','0x4']),(2,'jmp',['0x6']),(4,'mov',['edi','0x5']),(5,'jmp',['0x6']),(6,'cmp',['eax','edi'])])
        self.assertIsNone(fn.register_constant_at(6,'edi'))
    def test_partial_write_is_rejected(self):
        fn=function([(0,'mov',['edi','0x4']),(1,'mov',['di','0x2']),(2,'cmp',['eax','edi'])])
        self.assertIsNone(fn.register_constant_at(2,'edi'))
    def test_caller_saved_call_clobber_is_rejected(self):
        fn=function([(0,'mov',['edx','0x4']),(1,'call',['0x500000']),(2,'cmp',['eax','edx'])])
        self.assertIsNone(fn.register_constant_at(2,'edx'))
    def test_same_definitions_and_unreachable_code(self):
        fn=function([(0,'mov',['edi','0x4']),(1,'jmp',['0x5']),(3,'mov',['edi','0x7']),(4,'jmp',['0x5']),(5,'cmp',['eax','edi'])])
        self.assertEqual(fn.register_constant_at(5,'edi'),4)

if __name__=='__main__':unittest.main()
