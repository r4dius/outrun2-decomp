#!/usr/bin/env python3
"""Passing a mirror by value or assigning it in a test cannot feed live state."""
import contextlib
import importlib.util
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

source=Path(__file__).resolve().parents[1]/'tools'/'decomp_unwritten_mirrors.py'
spec=importlib.util.spec_from_file_location('mirror_audit',source)
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)

class MirrorAudit(unittest.TestCase):
 def scan(self,writer='',test_writer='',strict=True):
  with tempfile.TemporaryDirectory() as tmp:
   root=Path(tmp);(root/'src').mkdir();(root/'tests').mkdir()
   (root/'src'/'world.hpp').write_text('struct World {\n    float grip_800aac{};\n};\n')
   (root/'src'/'use.cpp').write_text('void use(){ consume({c.grip_800aac}); '+writer+' }\n')
   (root/'tests'/'test.cpp').write_text(test_writer)
   with patch.object(audit,'ROOT',str(root)),patch.object(audit,'ALLOW',str(root/'allow.txt')),patch.object(sys,'argv',['audit','--strict' if strict else '--check']),contextlib.redirect_stdout(io.StringIO()):
    return audit.main()
 def test_value_argument_is_not_a_writer(self):self.assertEqual(self.scan(),1)
 def test_runtime_assignment_is_a_writer(self):self.assertEqual(self.scan(writer='c.grip_800aac=owner.grip;'),0)
 def test_test_only_assignment_does_not_feed_runtime(self):self.assertEqual(self.scan(test_writer='void test(){c.grip_800aac=1;}'),1)
 def test_compatibility_mode_retains_reference_assumption(self):self.assertEqual(self.scan(strict=False),0)
if __name__=='__main__':unittest.main()
