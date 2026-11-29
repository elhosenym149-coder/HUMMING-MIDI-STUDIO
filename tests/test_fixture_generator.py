import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GENERATOR = ROOT / "tools" / "generate_synthetic_fixtures.py"


class SyntheticFixtureGeneratorTests(unittest.TestCase):
    def test_generation_is_deterministic_and_wav_metadata_is_valid(self):
        with tempfile.TemporaryDirectory() as first, tempfile.TemporaryDirectory() as second:
            subprocess.run(
                [sys.executable, str(GENERATOR), "--output-dir", first],
                check=True,
                capture_output=True,
                text=True,
            )
            subprocess.run(
                [sys.executable, str(GENERATOR), "--output-dir", second],
                check=True,
                capture_output=True,
                text=True,
            )

            first_manifest = json.loads((Path(first) / "manifest.json").read_text())
            second_manifest = json.loads((Path(second) / "manifest.json").read_text())
            self.assertEqual(first_manifest, second_manifest)
            self.assertEqual(len(first_manifest["fixtures"]), 11)
            fixture_ids = {record["fixture_id"] for record in first_manifest["fixtures"]}
            self.assertIn("microtone_440_plus_50c", fixture_ids)
            self.assertIn("microtonal_glide_220_plus_100c", fixture_ids)
            self.assertIn("legato_two_note_phrase", fixture_ids)

            for record in first_manifest["fixtures"]:
                first_file = Path(first) / record["file"]
                second_file = Path(second) / record["file"]
                self.assertEqual(first_file.read_bytes(), second_file.read_bytes())
                digest = hashlib.sha256(first_file.read_bytes()).hexdigest()
                self.assertEqual(digest, record["sha256"])

                with wave.open(str(first_file), "rb") as wav:
                    self.assertEqual(wav.getnchannels(), 1)
                    self.assertEqual(wav.getsampwidth(), 2)
                    self.assertEqual(wav.getframerate(), 44_100)
                    self.assertEqual(wav.getnframes(), 44_100)


if __name__ == "__main__":
    unittest.main()
