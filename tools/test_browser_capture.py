"""Bounded screenshot recovery must never bypass the original image gate."""
import json
from pathlib import Path
import tempfile
import unittest
from types import ModuleType
from unittest.mock import patch

from browser_capture import capture_page


class CaptureRecoveryTests(unittest.TestCase):
    def fixture(self, failures):
        class ProtocolError(Exception):
            pass
        class Page:
            calls = 0
            def evaluate(self, expression):
                return {'ready': 'complete', 'visibility': 'visible', 'width': 1440, 'height': 2800}
            def screenshot(self, *, path, full_page):
                self.calls += 1
                if self.calls <= len(failures):
                    raise ProtocolError(failures[self.calls - 1])
                assert full_page is True
                Path(path).write_bytes(b'explicit screenshot fixture')
        module = ModuleType("playwright.sync_api")
        module.Error = ProtocolError
        return Page(), ProtocolError, patch.dict("sys.modules", {"playwright": ModuleType("playwright"), "playwright.sync_api": module})

    def test_only_observed_protocol_error_gets_bounded_recovery(self):
        transient = 'Page.screenshot: Protocol error (Page.captureScreenshot): Unable to capture screenshot'
        with tempfile.TemporaryDirectory() as temp:
            page, error, runtime = self.fixture([transient])
            with runtime:
                result = capture_page(page, Path(temp) / 'full.png')
            self.assertTrue(result['captured'])
            self.assertEqual(page.calls, 2)
            self.assertEqual(result['attempts'][0]['error'], transient)
            self.assertTrue((Path(temp) / 'full.png').is_file())

    def test_persistent_error_remains_failure_after_three_attempts(self):
        transient = 'Page.captureScreenshot: Unable to capture screenshot'
        with tempfile.TemporaryDirectory() as temp:
            page, error, runtime = self.fixture([transient] * 3)
            with runtime, self.assertRaises(error):
                capture_page(page, Path(temp) / 'full.png')
            self.assertEqual(page.calls, 3)
            self.assertFalse((Path(temp) / 'full.png').exists())
            self.assertFalse(json.loads((Path(temp) / 'full.capture.json').read_text())['captured'])

    def test_other_errors_are_not_retried(self):
        with tempfile.TemporaryDirectory() as temp:
            page, error, runtime = self.fixture(['Target page, context or browser has been closed'])
            with runtime, self.assertRaises(error):
                capture_page(page, Path(temp) / 'full.png')
            self.assertEqual(page.calls, 1)


if __name__ == '__main__':
    unittest.main()
