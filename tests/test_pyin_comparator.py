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
            [222.55419501],
            [0.99],
            44_100,
            2048,
            512,
            "glide_220_330",
            0.5,
        )
        self.assertLess(report["pitch"]["median_absolute_error_cents"], 0.001)


    def test_non_positive_or_infinite_f0_is_rejected(self):
        for invalid_f0 in (0.0, -220.0, float("inf"), float("-inf")):
            with self.subTest(f0=invalid_f0):
                with self.assertRaises(ValueError):
                    build_aligned_metrics(
                        [invalid_f0], [0.99], 44_100, 2048, 512, "tone_220", 0.5
                    )

    def test_out_of_range_voiced_probability_is_rejected(self):
        for invalid_probability in (-0.01, 1.01, float("inf"), float("-inf")):
            with self.subTest(probability=invalid_probability):
                with self.assertRaises(ValueError):
                    build_aligned_metrics(
                        [220.0], [invalid_probability], 44_100, 2048, 512, "tone_220", 0.5
                    )

    def test_extreme_numeric_inputs_are_rejected_as_value_errors(self):
        huge_integer = 10 ** 400
        with self.assertRaises(ValueError):
            build_aligned_metrics(
                [huge_integer], [0.99], 44_100, 2048, 512, "tone_220", 0.5
            )
        with self.assertRaises(ValueError):
            build_aligned_metrics(
                [220.0], [0.99], 44_100, 2048, 512, "tone_220", huge_integer
            )

    def test_invalid_frame_configuration_and_threshold_are_rejected(self):
        with self.assertRaises(ValueError):
            build_aligned_metrics([220.0], [0.99], 0, 2048, 512, "tone_220", 0.5)
        with self.assertRaises(ValueError):
            build_aligned_metrics([220.0], [0.99], 44_100, 1, 512, "tone_220", 0.5)
        with self.assertRaises(ValueError):
            build_aligned_metrics([220.0], [0.99], 44_100, 2048, 0, "tone_220", 0.5)
        with self.assertRaises(ValueError):
            build_aligned_metrics([220.0], [0.99], 44_100, 2048, 512, "tone_220", 1.1)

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
