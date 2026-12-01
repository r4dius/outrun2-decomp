"""Prevent incomplete or stale rendering receipts from being promoted."""
import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location(
    "rendering_candidate", Path(__file__).resolve().parents[1] / "tools/validate_rendering_candidate.py"
)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class RenderingReceiptTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="outrun-rendering-receipt-")
        self.base = Path(self.temporary.name).resolve()
        assert self.base.parent == Path(tempfile.gettempdir()).resolve()
        self.addCleanup(self.temporary.cleanup)
        def item(name, data):
            (self.base / name).write_bytes(data)
            return {"path": name, "sha256": hashlib.sha256(data).hexdigest()}
        binary = item("candidate.bin", b"binary")
        source = item("source.cpp", b"source")
        evidence = item("evidence.txt", b"observed results")
        self.receipt = {
            "platform": "switch", "artifact": binary, "build_id": "matching-symbol-build-id",
            "sources": [source], "scenarios": {
                name: {"status": "pass", "binary_sha256": binary["sha256"], "evidence": [evidence]}
                for name in module.REQUIRED_SWITCH
            }
        }

    def errors(self):
        return module.validate(self.receipt, self.base)

    def test_complete_matching_receipt(self):
        self.assertEqual(self.errors(), [])

    def test_pending_or_failed_scenario(self):
        for state in ("pending", "fail"):
            self.receipt["scenarios"]["bloom"]["status"] = state
            self.assertTrue(any("bloom:" in error for error in self.errors()))

    def test_other_binary_cannot_inherit_result(self):
        self.receipt["scenarios"]["intro"]["binary_sha256"] = "0" * 64
        self.assertTrue(any("another binary" in error for error in self.errors()))

    def test_changed_binary_or_source(self):
        for name in ("candidate.bin", "source.cpp"):
            (self.base / name).write_bytes(b"changed")
            self.assertTrue(any("SHA256 differs" in error for error in self.errors()))

    def test_evidence_is_required_and_verified(self):
        self.receipt["scenarios"]["capture"]["evidence"] = []
        self.assertTrue(any("capture: evidence" in error for error in self.errors()))
        (self.base / "evidence.txt").write_bytes(b"replaced")
        self.assertTrue(any("evidence: SHA256 differs" in error for error in self.errors()))

    def test_symbols_and_source_manifest_are_required(self):
        self.receipt.pop("build_id")
        self.receipt["sources"] = []
        self.assertEqual(len(self.errors()), 2)


if __name__ == "__main__":
    unittest.main()
