import unittest

from tools.hms_consensus_to_hypotheses import consensus_to_hypotheses


def consensus():
    # 10 ms frame hop at 1 kHz; a 50-cent pitch must remain continuous.
    return {
        "schema_version": "hms.pitch_consensus.v1",
        "method": "confidence_weighted_median_cents",
        "reference_model_id": "rmvpe",
        "frames": [
            {"time_ns": i * 10_000_000, "voiced": i < 5 or i >= 7,
             "f0_hz": 440.0 * (2 ** (50.0 / 1200.0)) if i < 5 or i >= 7 else None,
             "confidence": 0.9 if i < 5 or i >= 7 else 0.0,
             "model_count": 2 if i < 5 or i >= 7 else 0,
             "pitch_spread_cents": 3.0 if i < 5 or i >= 7 else None,
             "observations": [{"model_id": "rmvpe"}] if i < 5 or i >= 7 else []}
            for i in range(10)
        ],
    }


class ConsensusAdapterTests(unittest.TestCase):
    def test_builds_hypotheses_and_preserves_quarter_tone(self):
        result = consensus_to_hypotheses(consensus(), 1000, 1000, 10,
                                          max_unvoiced_gap_ms=15,
                                          minimum_voiced_frames=3)
        self.assertEqual(len(result["hypotheses"]), 2)
        first = result["hypotheses"][0]
        self.assertAlmostEqual(first["median_pitch_cents_a4"], 50.0, places=5)
        self.assertEqual(first["pitch_curve"][0]["model_count"], 2)
        self.assertEqual(first["pitch_curve"][0]["observations"][0]["model_id"], "rmvpe")
        self.assertFalse(result["provenance"]["pitch_quantization_applied"])

    def test_source_sample_geometry_is_required(self):
        with self.assertRaises(ValueError):
            consensus_to_hypotheses(consensus(), 0, 1000, 10)

    def test_rejects_non_monotonic_timestamps(self):
        data = consensus()
        data["frames"][2]["time_ns"] = data["frames"][1]["time_ns"]
        with self.assertRaises(ValueError):
            consensus_to_hypotheses(data, 1000, 1000, 10)

    def test_rejects_invalid_voiced_frequency(self):
        data = consensus()
        data["frames"][0]["f0_hz"] = float("nan")
        with self.assertRaises(ValueError):
            consensus_to_hypotheses(data, 1000, 1000, 10)


    def test_rejects_frame_at_source_end(self):
        data = consensus()
        data["frames"][-1]["time_ns"] = 1_000_000_000
        with self.assertRaises(ValueError):
            consensus_to_hypotheses(data, 1000, 1000, 10)

    def test_rejects_unknown_schema(self):
        data = consensus()
        data["schema_version"] = "unknown"
        with self.assertRaises(ValueError):
            consensus_to_hypotheses(data, 1000, 1000, 10)


if __name__ == "__main__":
    unittest.main()
