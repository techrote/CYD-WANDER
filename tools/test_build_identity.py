"""Reject stale source/output pairs rather than attaching a newer Git label."""

from pathlib import Path
import tempfile
import unittest

import build_identity


class BuildIdentityTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.previous_root = build_identity.ROOT
        build_identity.ROOT = self.root
        for relative in ("include/game.h", "src/game/game.cpp", "web/index.html", "tools/build_identity.py", "tools/build.py", "tests/fixtures/hidden/hidden-complete-v3.wander.hex", "tests/fixtures/hidden/manifest.json", "docs/living-landscapes/EVALUATE-RAINWARD.md"):
            path = self.root / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("qualification source\n")
        self.output = self.root / "wander.js"
        self.output.write_text("compiled artifact\n")
        self.receipt = self.root / "receipt.json"
        build_identity.write_receipt("browser", self.receipt, [self.output])

    def tearDown(self):
        build_identity.ROOT = self.previous_root
        self.temporary.cleanup()

    def test_unchanged_inputs_and_output_validate(self):
        self.assertEqual(build_identity.verify_receipt("browser", self.receipt)["kind"], "browser")

    def test_source_change_requires_rebuild(self):
        (self.root / "src/game/game.cpp").write_text("new game source\n")
        with self.assertRaisesRegex(RuntimeError, "Source differs"):
            build_identity.verify_receipt("browser", self.receipt)

    def test_modified_binary_is_rejected(self):
        self.output.write_text("changed artifact\n")
        with self.assertRaisesRegex(RuntimeError, "output does not match"):
            build_identity.verify_receipt("browser", self.receipt)

    def test_source_changes_during_compile_are_rejected(self):
        snapshot = build_identity.inputs("browser")
        (self.root / "web/index.html").write_text("changed during build\n")
        with self.assertRaisesRegex(RuntimeError, "changed during compilation"):
            build_identity.write_receipt("browser", self.receipt, [self.output], snapshot)

    def test_missing_receipt_is_rejected(self):
        self.receipt.unlink()
        with self.assertRaisesRegex(RuntimeError, "missing or unreadable"):
            build_identity.verify_receipt("browser", self.receipt)


if __name__ == "__main__":
    unittest.main()
