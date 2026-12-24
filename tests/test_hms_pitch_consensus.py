import math
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.hms_pitch_consensus import fuse


def document():
    return {
        "schema_version": "hms.pitch_observations.v1",
        "estimators": [
            {"model_id": "rmvpe", "weight": 1.0, "frames": [
                {"time_ns": 0, "voiced": True, "f0_hz": 440.0, "confidence": 0.9},
                {"time_ns": 10_000_000, "voiced": True, "f0_hz": 466.1637615, "confidence": 0.8},
                {"time_ns": 20_000_000, "voiced": False, "f0_hz": None, "confidence": 0.7},
            ]},
            {"model_id": "crepe.tiny.onnx", "weight": 1.0, "frames": [
                {"time_ns": 1_000_000, "voiced": True, "f0_hz": 440.0, "confidence": 0.8},
                {"time_ns": 11_000_000, "voiced": True, "f0_hz": 466.1637615, "confidence": 0.9},
                {"time_ns": 21_000_000, "voiced": False, "f0_hz": None, "confidence": 0.8},
            ]},
        ],
    }


class PitchConsensusTests(unittest.TestCase):
    def test_aligns_and_fuses_models_in_cents_domain(self):
        result = fuse(document())
        self.assertEqual(len(result["frames"]), 3)
        self.assertAlmostEqual(result["frames"][0]["pitch_cents_a4"], 0.0, places=5)
        self.assertAlmostEqual(result["frames"][1]["pitch_cents_a4"], 100.0, places=3)
        self.assertTrue(result["frames"][0]["voiced"])
        self.assertEqual(result["frames"][0]["model_count"], 2)

    def test_quarter_tone_is_not_quantized_away(self):
        data = document()
        for estimator in data["estimators"]:
            estimator["frames"][0]["f0_hz"] = 440.0 * 2 ** (50.0 / 1200.0)
        result = fuse(data)
        self.assertAlmostEqual(result["frames"][0]["pitch_cents_a4"], 50.0, places=5)

    def test_preserves_raw_observations_and_reports_disagreement(self):
        data = document()
        data["estimators"][1]["frames"][0]["f0_hz"] = 440.0 * 2 ** (300.0 / 1200.0)
        result = fuse(data)
        frame = result["frames"][0]
        self.assertEqual(len(frame["observations"]), 2)
        self.assertGreater(frame["pitch_spread_cents"], 299.0)

    def test_can_require_model_agreement(self):
        data = document()
        data["estimators"][1]["frames"][0]["voiced"] = False
        data["estimators"][1]["frames"][0]["f0_hz"] = None
        result = fuse(data, min_voiced_models=2)
        self.assertFalse(result["frames"][0]["voiced"])
        self.assertIsNone(result["frames"][0]["f0_hz"])

    def test_rejects_nan_and_invalid_voicing(self):
        data = document()
        data["estimators"][0]["frames"][0]["confidence"] = float("nan")
        with self.assertRaises(ValueError):
            fuse(data)
        data = document()
        data["estimators"][0]["frames"][0]["voiced"] = "yes"
        with self.assertRaises(ValueError):
            fuse(data)

    def test_rejects_duplicate_model_ids(self):
        data = document()
        data["estimators"][1]["model_id"] = "rmvpe"
        with self.assertRaises(ValueError):
            fuse(data)


if __name__ == "__main__":
    unittest.main()
