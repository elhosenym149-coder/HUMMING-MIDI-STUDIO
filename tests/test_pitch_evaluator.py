import math
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.evaluate_pitch_trajectory import evaluate, load_ground_truth  # noqa: E402


class PitchTrajectoryEvaluatorTests(unittest.TestCase):
    def test_voicing_and_pitch_metrics(self):
        trajectory = {
            "frames": [
                {"time_ns": 0, "voiced": True, "f0_hz": 220.0},
                {"time_ns": 10, "voiced": True, "f0_hz": 440.0},
                {"time_ns": 20, "voiced": True, "f0_hz": 220.0},
                {"time_ns": 30, "voiced": False, "f0_hz": None},
            ]
        }
        truth = {
            0: {"voiced": True, "f0_hz": 220.0},
            10: {"voiced": True, "f0_hz": 220.0},
            20: {"voiced": False, "f0_hz": None},
            30: {"voiced": True, "f0_hz": 220.0},
        }
        report = evaluate(trajectory, truth)
        self.assertEqual(report["matched_frames"], 4)
        self.assertEqual(report["voicing"]["true_positive"], 2)
        self.assertEqual(report["voicing"]["false_positive"], 1)
        self.assertEqual(report["voicing"]["false_negative"], 1)
        self.assertAlmostEqual(report["voicing"]["precision"], 2 / 3)
        self.assertAlmostEqual(report["voicing"]["recall"], 2 / 3)
        self.assertEqual(report["pitch"]["octave_error_count"], 1)
        self.assertEqual(report["pitch"]["gross_pitch_error_count"], 1)

    def test_unmatched_prediction_frames_are_counted(self):
        report = evaluate(
            {"frames": [{"time_ns": 5, "voiced": False, "f0_hz": None}]},
            {10: {"voiced": False, "f0_hz": None}},
        )
        self.assertEqual(report["unmatched_prediction_frames"], 1)
        self.assertEqual(report["matched_frames"], 0)

    def test_unmatched_ground_truth_frames_are_counted(self):
        report = evaluate(
            {"frames": [{"time_ns": 0, "voiced": False, "f0_hz": None}]},
            {
                0: {"voiced": False, "f0_hz": None},
                10: {"voiced": True, "f0_hz": 220.0},
            },
        )
        self.assertEqual(report["unmatched_ground_truth_frames"], 1)

    def test_duplicate_prediction_timestamps_are_rejected(self):
        with self.assertRaises(ValueError):
            evaluate(
                {
                    "frames": [
                        {"time_ns": 0, "voiced": False, "f0_hz": None},
                        {"time_ns": 0, "voiced": False, "f0_hz": None},
                    ]
                },
                {0: {"voiced": False, "f0_hz": None}},
            )

    def test_non_boolean_prediction_voicing_is_rejected(self):
        with self.assertRaises(ValueError):
            evaluate(
                {"frames": [{"time_ns": 0, "voiced": "false", "f0_hz": None}]},
                {0: {"voiced": False, "f0_hz": None}},
            )

    def test_fractional_and_out_of_range_timestamps_are_rejected(self):
        with self.assertRaises(ValueError):
            evaluate(
                {"frames": [{"time_ns": 0.5, "voiced": False, "f0_hz": None}]},
                {},
            )
        with self.assertRaises(ValueError):
            evaluate(
                {"frames": [{"time_ns": 2**63, "voiced": False, "f0_hz": None}]},
                {},
            )

    def test_extremely_large_frequency_is_rejected_without_crashing(self):
        with self.assertRaises(ValueError):
            evaluate(
                {"frames": [{"time_ns": 0, "voiced": True, "f0_hz": 10**1000}]},
                {0: {"voiced": True, "f0_hz": 220.0}},
            )

    def test_extreme_finite_frequencies_produce_finite_cents_error(self):
        report = evaluate(
            {"frames": [{"time_ns": 0, "voiced": True, "f0_hz": 1e308}]},
            {0: {"voiced": True, "f0_hz": 1e-308}},
        )
        self.assertTrue(math.isfinite(report["pitch"]["median_absolute_error_cents"]))

    def test_boolean_gross_error_threshold_is_rejected(self):
        with self.assertRaises(ValueError):
            evaluate(
                {"frames": []},
                {},
                gross_error_threshold_cents=True,
            )

    def test_prediction_timestamps_must_be_strictly_increasing(self):
        with self.assertRaises(ValueError):
            evaluate(
                {"frames": [
                    {"time_ns": 10, "voiced": False, "f0_hz": None},
                    {"time_ns": 5, "voiced": False, "f0_hz": None},
                ]},
                {},
            )

    def test_ground_truth_timestamps_must_be_strictly_increasing(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ground_truth.csv"
            path.write_text(
                "time_ns,voiced,f0_hz\n10,false,\n5,false,\n",
                encoding="utf-8",
            )
            with self.assertRaises(ValueError):
                load_ground_truth(path)

    def test_invalid_frequency_is_rejected_even_on_unvoiced_csv_row(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ground_truth.csv"
            path.write_text("time_ns,voiced,f0_hz\n0,false,nan\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                load_ground_truth(path)

    def test_unvoiced_rows_must_not_carry_frequency(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ground_truth.csv"
            path.write_text("time_ns,voiced,f0_hz\n0,false,220\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                load_ground_truth(path)

    def test_duplicate_ground_truth_timestamps_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ground_truth.csv"
            path.write_text(
                "time_ns,voiced,f0_hz\n0,true,220\n0,false,\n",
                encoding="utf-8",
            )
            with self.assertRaises(ValueError):
                load_ground_truth(path)

    def test_incomplete_csv_rows_are_rejected_as_value_errors(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ground_truth.csv"
            path.write_text("time_ns,voiced,f0_hz\n0\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                load_ground_truth(path)

    def test_non_integer_csv_timestamp_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ground_truth.csv"
            path.write_text("time_ns,voiced,f0_hz\n1.5,false,\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                load_ground_truth(path)

    def test_csv_requires_expected_columns_and_valid_voiced_frequency(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "ground_truth.csv"
            path.write_text("time_ns,voiced,f0_hz\n0,true,\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                load_ground_truth(path)


if __name__ == "__main__":
    unittest.main()
