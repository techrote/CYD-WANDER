"""Reject the concrete incomplete-review packaging failure and unsafe links."""
from pathlib import Path
import tempfile
import unittest

from review_assets import verify_review_assets


class ReviewInventoryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / "001REVIEW.html").write_text(
            '<a href="gallery/index.html">Gallery</a><video src="travel.webm"></video>')
        (self.root / "gallery").mkdir()
        (self.root / "gallery/index.html").write_text('<img src="frame.png">')
        (self.root / "gallery/frame.png").write_bytes(b"retained image fixture")
        (self.root / "travel.webm").write_bytes(b"retained video fixture")

    def test_complete_recursive_review_and_relative_spaces(self):
        (self.root / "gallery/field notes.md").write_text("retained notes")
        with (self.root / "gallery/index.html").open("a") as file:
            file.write('<a href="field%20notes.md#state">Notes</a>')
        report = verify_review_assets(self.root)
        self.assertEqual(len(report["pages"]), 2)
        self.assertEqual(report["videos"], ["travel.webm"])
        self.assertEqual(len(report["local_assets"]), 4)

    def test_missing_clip_and_nested_image_fail(self):
        for name in ("travel.webm", "gallery/frame.png"):
            path = self.root / name
            saved = path.read_bytes()
            path.unlink()
            with self.assertRaisesRegex(ValueError, "Missing offline review asset"):
                verify_review_assets(self.root)
            path.write_bytes(saved)

    def test_external_video_and_escape_fail(self):
        for source in ("https://example.invalid/remote.webm", "../outside.webm", "/outside.webm", "C:/outside.webm"):
            with self.subTest(source=source):
                (self.root / "001REVIEW.html").write_text('<video src="' + source + '"></video>')
                with self.assertRaises(ValueError):
                    verify_review_assets(self.root)


if __name__ == "__main__":
    unittest.main()
