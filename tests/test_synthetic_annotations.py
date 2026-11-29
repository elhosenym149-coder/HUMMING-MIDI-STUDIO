import csv
import hashlib
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.generate_synthetic_annotations import write_annotations  # noqa: E402


class SyntheticAnnotationTests(unittest.TestCase):
    def test_metadata_declares_distinct_frame_and_pitch_references(self):
        fixture = {
            "fixture_id": "glide_220_330",
            "sample_rate_hz": 44_100,
            "sample_count": 44_100,
            "sha256": "a" * 64,
        }
        with tempfile.TemporaryDirectory() as temporary:
            csv_path = write_annotations(fixture, Path(temporary), 2048, 512)
            metadata_path = Path(temporary) / "glide_220_330.frames.metadata.json"
            metadata = json.loads(metadata_path.read_text(encoding="utf-8"))
            self.assertEqual(metadata["timestamp_reference"], "analysis_window_start")
            self.assertEqual(metadata["pitch_reference"], "analysis_window_center")
            self.assertEqual(metadata["fixture_sha256"], fixture["sha256"])
            self.assertEqual(metadata["annotation_file"], csv_path.name)
            self.assertEqual(metadata["frame_size_samples"], 2048)
            self.assertEqual(metadata["hop_size_samples"], 512)
            self.assertEqual(metadata["annotation_sha256"], hashlib.sha256(csv_path.read_bytes()).hexdigest())
            with csv_path.open("r", encoding="utf-8", newline="") as stream:
                rows = csv.DictReader(stream)
                first_frame = next(rows)
            self.assertEqual(first_frame["time_ns"], "0")
            expected_center_pitch = 220.0 + 110.0 * (1024 / 44_100)
            self.assertAlmostEqual(float(first_frame["f0_hz"]), expected_center_pitch, places=8)

    def test_microtonal_annotations_preserve_quarter_tone_and_continuous_glide(self):
        import math

        quarter_tone = {
            "fixture_id": "microtone_440_plus_50c",
            "sample_rate_hz": 44_100,
            "sample_count": 44_100,
            "sha256": "c" * 64,
        }
        micro_glide = {
            "fixture_id": "microtonal_glide_220_plus_100c",
            "sample_rate_hz": 44_100,
            "sample_count": 44_100,
            "sha256": "d" * 64,
        }
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            quarter_csv = write_annotations(quarter_tone, root / "quarter", 2048, 512)
            glide_csv = write_annotations(micro_glide, root / "glide", 2048, 512)
            with quarter_csv.open("r", encoding="utf-8", newline="") as stream:
                quarter_row = next(csv.DictReader(stream))
            with glide_csv.open("r", encoding="utf-8", newline="") as stream:
                glide_rows = list(csv.DictReader(stream))
        expected_quarter = 440.0 * (2.0 ** (50.0 / 1200.0))
        self.assertAlmostEqual(float(quarter_row["f0_hz"]), expected_quarter, places=8)
        first_center = 1024 / 44_100
        last_start = (len(glide_rows) - 1) * 512
        last_center = (last_start + 1024) / 44_100
        expected_first = 220.0 * (2.0 ** (100.0 * first_center / 1200.0))
        expected_last = 220.0 * (2.0 ** (100.0 * last_center / 1200.0))
        self.assertAlmostEqual(float(glide_rows[0]["f0_hz"]), expected_first, places=8)
        self.assertAlmostEqual(float(glide_rows[-1]["f0_hz"]), expected_last, places=8)
        self.assertGreater(1200.0 * math.log2(expected_last / expected_first), 90.0)

    def test_fixture_shorter_than_frame_is_rejected(self):
        fixture = {
            "fixture_id": "tone_220",
            "sample_rate_hz": 44_100,
            "sample_count": 1024,
            "sha256": "b" * 64,
        }
        with tempfile.TemporaryDirectory() as temporary:
            with self.assertRaises(ValueError):
                write_annotations(fixture, Path(temporary), 2048, 512)


if __name__ == "__main__":
    unittest.main()
