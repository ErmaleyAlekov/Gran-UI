"""Регрессии выбора тега совместимости / Compatibility tag selection regressions."""
import subprocess
import unittest
from unittest.mock import patch

from compatibility import baseline


class BaselineTests(unittest.TestCase):
    def test_main_uses_latest_reachable_minor_tag(self):
        with patch("compatibility.subprocess.check_output", return_value="v0.4.1\nv0.4.0\nv0.3.0\n"):
            self.assertEqual(baseline("main"), ("v0.4.0", False))

    def test_first_minor_preview_uses_previous_minor_tag(self):
        with (
            patch("compatibility.subprocess.run", return_value=subprocess.CompletedProcess([], 1)),
            patch("compatibility.subprocess.check_output", return_value="v0.5.0\nv0.3.0\nv0.2.0\n"),
            patch("compatibility.header_version", return_value=(0, 4, 0)),
        ):
            self.assertEqual(baseline("release/0.4"), ("v0.3.0", False))

    def test_tagged_release_keeps_strict_baseline(self):
        with patch("compatibility.subprocess.run", return_value=subprocess.CompletedProcess([], 0)):
            self.assertEqual(baseline("release/0.4"), ("v0.4.0", True))

    def test_first_minor_preview_cannot_skip_expected_baseline(self):
        with (
            patch("compatibility.subprocess.run", return_value=subprocess.CompletedProcess([], 1)),
            patch("compatibility.subprocess.check_output", return_value="v0.2.0\n"),
            patch("compatibility.header_version", return_value=(0, 4, 0)),
        ):
            with self.assertRaisesRegex(ValueError, "Missing reachable release baseline v0.3.0"):
                baseline("release/0.4")

    def test_patch_requires_its_initial_release_tag(self):
        with (
            patch("compatibility.subprocess.run", return_value=subprocess.CompletedProcess([], 1)),
            patch("compatibility.header_version", return_value=(0, 4, 1)),
        ):
            with self.assertRaisesRegex(ValueError, "Missing required release baseline v0.4.0"):
                baseline("release/0.4")


if __name__ == "__main__":
    unittest.main()
