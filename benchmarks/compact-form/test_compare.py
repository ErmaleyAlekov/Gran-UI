"""Threshold and input integrity checks for the P.11 performance gate."""
import copy
import json
import tempfile
import unittest
from decimal import Decimal
from pathlib import Path

from compare import compare, read_rounds, report


class RegressionGate(unittest.TestCase):
    def setUp(self):
        path = Path(__file__).with_name("windows-x64-2026-12-19.jsonl")
        self.base = read_rounds(path, ["Gran"])
        self.current = copy.deepcopy(self.base)

    def status(self, reasons=None):
        return report(compare(self.base, self.current), reasons or {})[1]

    def scale(self, field, factor):
        for row in self.current["Gran"].values():
            row[field] *= Decimal(factor)

    def test_boundary_for_all_four_metrics(self):
        for field in ("privateBytes", "startupMs", "frameMs", "payloadBytes"):
            with self.subTest(field=field):
                self.current = copy.deepcopy(self.base)
                self.scale(field, "1.10")
                self.assertEqual(self.status(), 0)
                self.scale(field, "1.000001")
                self.assertEqual(self.status(), 1)

    def test_exception_only_explains_one_metric(self):
        self.scale("startupMs", "1.2")
        self.scale("frameMs", "1.2")
        self.assertEqual(self.status({"Gran.startupMs": "known change"}), 1)
        self.assertEqual(self.status({"Gran.startupMs": "known change", "Gran.frameMs": "timer change"}), 0)

    def test_round_zero_excluded_and_display_mismatch_rejected(self):
        self.current["Gran"][0]["frameMs"] *= 1000
        self.assertEqual(self.status(), 0)
        self.current["Gran"][4]["dpi"] = Decimal(120)
        with self.assertRaises(ValueError):
            self.status()

    def test_missing_and_duplicate_rounds(self):
        row = {"name": "Gran", "round": 0, "frameMs": 50, "startupMs": 100,
               "privateBytes": 1000, "payloadBytes": 1000, "clientWidth": 960,
               "clientHeight": 620, "dpi": 96}
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "observations.jsonl"
            for records in ([row], [row, row]):
                path.write_text("\n".join(json.dumps(r) for r in records), encoding="utf-8")
                with self.assertRaises(ValueError):
                    read_rounds(path, ["Gran"])


if __name__ == "__main__":
    unittest.main()
