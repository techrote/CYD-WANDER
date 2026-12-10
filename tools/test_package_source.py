"""Adverse tests for independent package-to-Git source verification."""
import hashlib
import io
import json
from pathlib import Path
import subprocess
import tarfile
import tempfile
import unittest

from verify_package_source import verify


class SourceIdentityTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.repo = self.root / "repo"
        self.repo.mkdir()
        self.package = self.root / "package"
        self.package.mkdir()
        subprocess.run(["git", "init", "-q", str(self.repo)], check=True)
        self.sources = {"include/game.h": b"// immutable contract\n",
                        "src/game/game.cpp": b"// shared core\n",
                        "src/platform/esp32/main.cpp": b"// target adapter\n",
                        "tools/build_identity.py": b"# receipt boundary\n",
                        "tools/pio_receipt.py": b"# output receipt\n",
                        "platformio.ini": b"; pinned target\n",
                        "README.md": b"Preserve this non-compiled source too.\n"}
        for name, data in self.sources.items():
            path = self.repo / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        self.git("add", ".")
        self.git("-c", "user.name=Fixture", "-c", "user.email=fixture@example.invalid",
                 "commit", "-qm", "Independent source fixture")
        self.commit = self.git("rev-parse", "HEAD").decode().strip()
        self.tree = self.git("rev-parse", "HEAD^{tree}").decode().strip()
        self.inputs = {name: hashlib.sha256(data).hexdigest() for name, data in self.sources.items()
                       if name != "README.md"}
        self.kind = "firmware"
        self.write_metadata()
        self.write_tar(self.sources)

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.repo), *args])

    def write_metadata(self):
        digest = hashlib.sha256(json.dumps(self.inputs, sort_keys=True).encode()).hexdigest()
        (self.package / "manifest.json").write_text(json.dumps({"source_commit": self.commit,
            "source_tree": self.tree, "source_dirty": False, "build_input_fingerprint": digest}))
        (self.package / "build-receipt.json").write_text(json.dumps({"kind": self.kind,
            "inputs": self.inputs, "input_fingerprint": digest}))

    def write_tar(self, sources, extra=None):
        with tarfile.open(self.package / "source.tar.gz", "w:gz") as archive:
            for name, data in sources.items():
                item = tarfile.TarInfo(name)
                item.size = len(data)
                item.mode = 0o644
                archive.addfile(item, io.BytesIO(data))
            if extra is not None:
                archive.addfile(extra, io.BytesIO(b""))

    def test_all_committed_files_and_build_inputs_match(self):
        result = verify(self.package, self.repo, self.commit)
        self.assertEqual(result["source_archive_files_verified_against_git"], 7)
        self.assertEqual(result["receipt_inputs_verified_against_git"], 6)

    def test_relabelled_source_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "independently requested"):
            verify(self.package, self.repo, "0" * 40)
        self.tree = "f" * 40
        self.write_metadata()
        with self.assertRaisesRegex(ValueError, "independently retained"):
            verify(self.package, self.repo)

    def test_self_consistent_omitted_or_forged_receipt_is_rejected(self):
        original = dict(self.inputs)
        del self.inputs["include/game.h"]
        self.write_metadata()
        with self.assertRaisesRegex(ValueError, "inventory"):
            verify(self.package, self.repo)
        self.inputs = original
        self.inputs["include/game.h"] = hashlib.sha256(b"forged").hexdigest()
        self.write_metadata()
        with self.assertRaisesRegex(ValueError, "differs from Git"):
            verify(self.package, self.repo)

    def test_forged_and_missing_noncompiled_source_is_rejected(self):
        changed = dict(self.sources)
        changed["README.md"] = b"not the committed source\n"
        self.write_tar(changed)
        with self.assertRaisesRegex(ValueError, "Archived source differs"):
            verify(self.package, self.repo)
        del changed["README.md"]
        self.write_tar(changed)
        with self.assertRaisesRegex(ValueError, "omitted committed"):
            verify(self.package, self.repo)

    def test_duplicate_unsafe_and_symlink_members_are_rejected(self):
        for name, kind, expected in (("README.md", tarfile.REGTYPE, "Duplicate"),
                                     ("../outside", tarfile.REGTYPE, "Unsafe"),
                                     ("link", tarfile.SYMTYPE, "non-regular")):
            with self.subTest(name=name):
                extra = tarfile.TarInfo(name)
                extra.type = kind
                extra.linkname = "README.md" if kind == tarfile.SYMTYPE else ""
                self.write_tar(self.sources, extra)
                with self.assertRaisesRegex(ValueError, expected):
                    verify(self.package, self.repo)

    def test_browser_receipt_includes_the_actual_evaluation_journal_inputs(self):
        additions = {"src/platform/web/main.cpp": b"// actual compiled browser adapter\n",
                     "web/index.html": b"<html>offline game</html>\n",
                     "tools/build.py": b"# shared browser build\n",
                     "tests/fixtures/hidden/hidden-complete-v3.wander.hex": b"fixture bytes\n",
                     "tests/fixtures/hidden/manifest.json": b"{}\n",
                     "docs/living-landscapes/EVALUATE-RAINWARD.md": b"Explicit optional restore.\n"}
        self.sources.update(additions)
        for name, data in additions.items():
            path = self.repo / name; path.parent.mkdir(parents=True, exist_ok=True); path.write_bytes(data)
        self.git("add", ".")
        self.git("-c", "user.name=Fixture", "-c", "user.email=fixture@example.invalid", "commit", "-qm", "Browser journal provenance")
        self.commit = self.git("rev-parse", "HEAD").decode().strip()
        self.tree = self.git("rev-parse", "HEAD^{tree}").decode().strip()
        self.kind = "browser"
        self.inputs = {name: hashlib.sha256(data).hexdigest() for name, data in self.sources.items()
                       if name not in ("README.md", "src/platform/esp32/main.cpp", "platformio.ini", "tools/pio_receipt.py")}
        self.write_metadata()
        result = verify(self.package, self.repo, self.commit)
        self.assertEqual(result["receipt_inputs_verified_against_git"], 9)
        self.assertFalse(result["source_archive_required"])
        del self.inputs["tests/fixtures/hidden/manifest.json"]
        self.write_metadata()
        with self.assertRaisesRegex(ValueError, "inventory"):
            verify(self.package, self.repo)

    def test_retained_media_binds_source_and_output(self):
        (self.package / "001REVIEW.html").write_text("offline review fixture")
        for folder in ("gameplay", "world-gallery", "motion"):
            directory = self.package / "docs/living-landscapes" / folder
            directory.mkdir(parents=True)
            data = b"ordinary media fixture\n"
            (directory / "frame.txt").write_bytes(data)
            receipt = {"commit": self.commit, "tree": self.tree, "dirty": False, "inputs": self.inputs,
                       "input_fingerprint": hashlib.sha256(json.dumps(self.inputs, sort_keys=True).encode()).hexdigest(),
                       "outputs": {"frame.txt": {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}}}
            (directory / "source-receipt.json").write_text(json.dumps(receipt))
        self.assertEqual(len(verify(self.package, self.repo)["retained_media"]), 3)
        (self.package / "docs/living-landscapes/motion/frame.txt").write_bytes(b"substituted")
        with self.assertRaisesRegex(ValueError, "Retained media differs"):
            verify(self.package, self.repo)


if __name__ == "__main__":
    unittest.main()
