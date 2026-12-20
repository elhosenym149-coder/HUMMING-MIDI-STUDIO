import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from vst3_library_scanner import _strip_trailing_commas, parse_moduleinfo, scan_bundles


class Vst3ScannerTests(unittest.TestCase):
    def test_trailing_commas_removed_only_outside_strings(self):
        raw = json.dumps({"text": 'comma, } and escaped \\ path', "items": [1, 2]})
        raw = raw[:-1] + ",}"
        parsed = json.loads(_strip_trailing_commas(raw))
        self.assertEqual(parsed["text"], 'comma, } and escaped \\ path')
        self.assertEqual(parsed["items"], [1, 2])

    def test_reads_sdk_moduleinfo_with_trailing_commas(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "moduleinfo.json"
            path.write_text('{"Name":"HMS","Factory Info":{"Vendor":"HMS",},"Classes":[{"CID":"abc","Category":"Audio Module Class",},],}', encoding="utf-8")
            parsed = parse_moduleinfo(path)
            self.assertEqual(parsed["Name"], "HMS")
            self.assertEqual(parsed["Classes"][0]["CID"], "abc")

    def test_scan_is_metadata_only_and_does_not_guess_instrument_profile(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            bundle = root / "Demo.vst3"
            meta = bundle / "Contents" / "Resources"
            meta.mkdir(parents=True)
            (meta / "moduleinfo.json").write_text(json.dumps({
                "Name": "Demo Synth", "Version": "1.2",
                "Factory Info": {"Vendor": "Example"},
                "Classes": [{"CID": "001122", "Category": "Audio Module Class",
                             "Name": "Demo Synth", "Sub Categories": ["Instrument"]}]
            }), encoding="utf-8")
            binary = bundle / "Contents" / "x86_64-win" / "Demo.vst3"
            binary.parent.mkdir(parents=True)
            binary.write_bytes(b"not executed")
            report = scan_bundles([root])
            self.assertEqual(report["summary"]["bundles_found"], 1)
            found = report["bundles"][0]
            self.assertFalse(found["binary_loaded"])
            self.assertIsNone(found["profile_match"])
            self.assertEqual(found["profile_match_status"], "unknown_manual_mapping_required")
            self.assertEqual(found["classes"][0]["class_id"], "001122")

    def test_bad_moduleinfo_is_reported_without_crashing_scan(self):
        with tempfile.TemporaryDirectory() as tmp:
            bundle = Path(tmp) / "Broken.vst3"
            meta = bundle / "Contents" / "Resources"
            meta.mkdir(parents=True)
            (meta / "moduleinfo.json").write_text("{broken", encoding="utf-8")
            report = scan_bundles([Path(tmp)])
            self.assertEqual(report["summary"]["bundles_found"], 0)
            self.assertEqual(len(report["errors"]), 1)


if __name__ == "__main__":
    unittest.main()
