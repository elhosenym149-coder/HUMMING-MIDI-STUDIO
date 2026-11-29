import copy
import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = ROOT / "schemas" / "umem-v0.2-draft.schema.json"
EXAMPLE_PATH = ROOT / "examples" / "umem-v0.2-draft.example.json"


class UmemJsonSchemaTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        cls.example = json.loads(EXAMPLE_PATH.read_text(encoding="utf-8"))
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema)

    def test_schema_is_valid_draft_2020_12(self):
        self.assertEqual(self.schema["$schema"], "https://json-schema.org/draft/2020-12/schema")

    def test_reference_example_passes_full_json_schema(self):
        self.assertEqual(list(self.validator.iter_errors(self.example)), [])

    def test_microtonal_roundtrip_candidate_passes_full_json_schema(self):
        fixture_path = ROOT / "examples" / "umem-v0.2-roundtrip-candidate.json"
        fixture = json.loads(fixture_path.read_text(encoding="utf-8"))
        self.assertEqual(list(self.validator.iter_errors(fixture)), [])
        self.assertEqual(len(fixture["tracks"][0]["events"]), 2)
        self.assertEqual(len(fixture["provenance"]), 3)

    def test_provenance_is_an_array_of_records(self):
        self.assertEqual(self.schema["properties"]["provenance"]["type"], "array")
        self.assertEqual(
            self.schema["properties"]["provenance"]["items"]["$ref"],
            "#/$defs/provenance",
        )
        self.assertEqual(self.schema["$defs"]["provenance"]["type"], "object")

    def test_legacy_single_provenance_object_is_rejected(self):
        document = copy.deepcopy(self.example)
        document["provenance"] = document["provenance"][0]
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_signed_int64_timestamp_overflow_is_rejected(self):
        document = copy.deepcopy(self.example)
        document["tracks"][0]["events"][0]["end_ns"] = 2**63
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_negative_source_sample_index_is_rejected(self):
        document = copy.deepcopy(self.example)
        document["tracks"][0]["events"][0]["source_refs"][0]["start_sample"] = -1
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_unknown_event_property_is_rejected(self):
        document = copy.deepcopy(self.example)
        document["tracks"][0]["events"][0]["unrecognized_field"] = "not allowed"
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_declared_zero_to_one_confidence_scale_is_bounded_when_uncalibrated(self):
        document = copy.deepcopy(self.example)
        confidence = document["tracks"][0]["events"][0]["confidence"]
        confidence["value"] = 1.2
        self.assertTrue(list(self.validator.iter_errors(document)))


    def test_calibrated_confidence_requires_probability_scale_and_range(self):
        document = copy.deepcopy(self.example)
        confidence = document["tracks"][0]["events"][0]["confidence"]
        confidence["calibrated_probability"] = True
        confidence["scale"] = "arbitrary"
        confidence["value"] = 1.2
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_document_requires_at_least_one_track(self):
        document = copy.deepcopy(self.example)
        document["tracks"] = []
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_audio_analysis_requires_nonempty_source_refs(self):
        document = copy.deepcopy(self.example)
        document["tracks"][0]["events"][0]["source_refs"] = []
        self.assertTrue(list(self.validator.iter_errors(document)))


    def test_signed_int64_timestamp_underflow_is_rejected(self):
        document = copy.deepcopy(self.example)
        document["tracks"][0]["events"][0]["start_ns"] = -(2**63) - 1
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_signed_int64_timestamp_boundaries_are_accepted(self):
        document = copy.deepcopy(self.example)
        event = document["tracks"][0]["events"][0]
        event["start_ns"] = -(2**63)
        event["end_ns"] = 2**63 - 1
        event["pitch_curve"]["points"][0]["time_ns"] = -(2**63)
        event["pitch_curve"]["points"][1]["time_ns"] = 2**63 - 1
        self.assertEqual(list(self.validator.iter_errors(document)), [])

    def test_sample_index_signed_int64_overflow_is_rejected(self):
        document = copy.deepcopy(self.example)
        document["tracks"][0]["events"][0]["source_refs"][0]["end_sample"] = 2**63
        self.assertTrue(list(self.validator.iter_errors(document)))

    def test_source_duration_signed_int64_overflow_is_rejected(self):
        document = copy.deepcopy(self.example)
        document["sources"][0]["duration_ns"] = 2**63
        self.assertTrue(list(self.validator.iter_errors(document)))

if __name__ == "__main__":
    unittest.main()
