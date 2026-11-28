import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.compare_pyin import build_aligned_metrics  # noqa: E402


class PyinComparatorAlignmentTests(unittest.TestCase):
    def test_stable_tone_uses_shared_frame_anchor_and_center_reference(self):
        report = build_aligned_metrics(
            [220.0, 220.0, 220.0],
            [0.99, 0.99, 0.99],
            44_100,
            2048,
            512,
            "tone_220",
            0.5,
        )
        self.assertEqual(report["matched_frames"], 3)
        self.assertEqual(report["voicing"]["f1"], 1.0)
        self.assertAlmostEqual(report["pitch"]["median_absolute_error_cents"], 0.0, places=8)

    def test_probability_gate_is_reflected_as_voicing_false_negatives(self):
        report = build_aligned_metrics(
            [220.0, 220.0],
            [0.1, 0.2],
            44_100,
            2048,
            512,
            "tone_220",
            0.5,
        )
        self.assertEqual(report["voicing"]["false_negative"], 2)
        self.assertEqual(report["pitch"]["voiced_comparison_frames"], 0)

    def test_glide_reference_is_sampled_at_window_center(self):
        report = build_aligned_metrics(
            [222.55328798],
            [0.99],
            44_100,
            2048,
            512,
            "glide_220_330",
            0.5,
        )
        self.assertLess(report["pitch"]["median_absolute_error_cents"], 0.001)

    def test_mismatched_estimator_arrays_are_rejected(self):
        with self.assertRaises(ValueError):
            build_aligned_metrics(
                [220.0],
                [],
                44_100,
                2048,
                512,
                "tone_220",
                0.5,
            )


if __name__ == "__main__":
    unittest.main()
