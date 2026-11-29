import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.validate_umem_draft import validate  # noqa: E402

EXAMPLE_PATH = ROOT / "examples" / "umem-v0.2-draft.example.json"


def example_document():
    return json.loads(EXAMPLE_PATH.read_text(encoding="utf-8"))


class UmemDraftValidatorTests(unittest.TestCase):
    def test_reference_example_passes(self):
        self.assertEqual(validate(example_document()), [])

    def test_document_requires_at_least_one_track(self):
        document = example_document()
        document["tracks"] = []
        self.assertTrue(any("at least one track" in error for error in validate(document)))

    def test_provenance_can_reference_prior_provenance_record(self):
        document = example_document()
        document["provenance"].append({
            "id": "post-process-001",
            "method": "smoothing",
            "method_version": "1",
            "parameters": {},
            "input_refs": ["analysis-001"]
        })
        event = document["tracks"][0]["events"][0]
        event["provenance_refs"] = ["post-process-001"]
        self.assertEqual(validate(document), [])

    def test_provenance_dependency_cycle_is_rejected(self):
        document = example_document()
        document["provenance"].append({
            "id": "post-process-001",
            "method": "smoothing",
            "method_version": "1",
            "parameters": {},
            "input_refs": ["analysis-001"]
        })
        document["provenance"][0]["input_refs"] = ["post-process-001"]
        self.assertTrue(any("dependency cycle" in error for error in validate(document)))

    def test_provenance_rejects_dangling_input_source_reference(self):
        document = example_document()
        document["provenance"][0]["input_refs"] = ["missing-source"]
        self.assertTrue(any("references unknown input id" in error for error in validate(document)))

    def test_uncalibrated_confidence_still_obeys_declared_zero_to_one_scale(self):
        document = example_document()
        confidence = document["tracks"][0]["events"][0]["confidence"]
        confidence["value"] = 1.2
        self.assertTrue(any("outside declared 0..1 scale" in error for error in validate(document)))


    def test_calibrated_confidence_requires_probability_scale_and_range(self):
        document = example_document()
        confidence = document["tracks"][0]["events"][0]["confidence"]
        confidence["calibrated_probability"] = True
        confidence["scale"] = "arbitrary"
        confidence["value"] = 1.2
        errors = validate(document)
        self.assertTrue(any("must use scale 0..1" in error for error in errors))
        self.assertTrue(any("must be within 0..1" in error for error in errors))

    def test_note_must_have_positive_duration(self):
        document = example_document()
        event = document["tracks"][0]["events"][0]
        event["end_ns"] = event["start_ns"]
        self.assertTrue(any("start_ns < end_ns" in error for error in validate(document)))

    def test_audio_derived_event_requires_source_reference(self):
        document = example_document()
        document["tracks"][0]["events"][0]["source_refs"] = []
        self.assertTrue(any("requires source_refs" in error for error in validate(document)))

    def test_dangling_provenance_reference_is_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["provenance_refs"] = ["missing"]
        self.assertTrue(any("unknown provenance id" in error for error in validate(document)))

    def test_pitch_curve_must_remain_inside_note(self):
        document = example_document()
        document["tracks"][0]["events"][0]["pitch_curve"]["points"][1]["time_ns"] = 2_000_000_000
        self.assertTrue(any("within the event" in error for error in validate(document)))

    def test_expression_curve_must_remain_inside_note(self):
        document = example_document()
        event = document["tracks"][0]["events"][0]
        event["expression_curves"] = [{
            "parameter": "amplitude",
            "unit": "normalized",
            "interpolation": "linear",
            "points": [
                {"time_ns": 0, "value": 0.5},
                {"time_ns": 2_000_000_000, "value": 0.8}
            ]
        }]
        self.assertTrue(any("expression curve points must lie within" in error for error in validate(document)))

    def test_malformed_expression_curve_timestamp_is_rejected_without_crashing(self):
        document = example_document()
        event = document["tracks"][0]["events"][0]
        event["expression_curves"] = [{
            "parameter": "amplitude",
            "unit": "normalized",
            "interpolation": "linear",
            "points": [
                {"time_ns": 0, "value": 0.5},
                {"time_ns": "late", "value": 0.8}
            ]
        }]
        self.assertTrue(any("expression curve times must be integer" in error for error in validate(document)))

    def test_signed_int64_event_time_overflow_is_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["end_ns"] = 2**63
        self.assertTrue(any("start_ns < end_ns" in error for error in validate(document)))

    def test_signed_int64_source_sample_overflow_is_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["source_refs"][0]["end_sample"] = 2**63
        self.assertTrue(any("source span must satisfy" in error for error in validate(document)))

    def test_fractional_sample_boundary_uses_ceil_of_nanosecond_duration(self):
        document = example_document()
        source = document["sources"][0]
        event = document["tracks"][0]["events"][0]
        source["duration_ns"] = 1_000_022_675
        event["end_ns"] = 1_000_022_675
        event["source_refs"][0]["end_sample"] = 44_101
        self.assertEqual(validate(document), [])

    def test_sample_span_one_frame_past_truncated_source_duration_is_rejected(self):
        document = example_document()
        source = document["sources"][0]
        event = document["tracks"][0]["events"][0]
        source["duration_ns"] = 1_000_022_675
        event["source_refs"][0]["end_sample"] = 44_102
        self.assertTrue(any("source span exceeds source duration" in error for error in validate(document)))

    def test_invalid_source_duration_is_rejected(self):
        document = example_document()
        document["sources"][0]["duration_ns"] = -1
        self.assertTrue(any("duration_ns must be a non-negative signed int64" in error for error in validate(document)))

    def test_boolean_event_timestamps_are_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["start_ns"] = True
        self.assertTrue(any("start_ns < end_ns" in error for error in validate(document)))

    def test_boolean_pitch_curve_timestamp_is_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["pitch_curve"]["points"][0]["time_ns"] = True
        self.assertTrue(any("pitch_curve times must be integer" in error for error in validate(document)))

    def test_unhashable_provenance_reference_is_rejected_without_crashing(self):
        document = example_document()
        document["tracks"][0]["events"][0]["provenance_refs"] = [["not-a-string-id"]]
        errors = validate(document)
        self.assertTrue(any("unknown provenance id" in error for error in errors))

    def test_unhashable_track_id_is_rejected_without_crashing(self):
        document = example_document()
        document["tracks"][0]["id"] = ["not-a-track-id"]
        errors = validate(document)
        self.assertTrue(any("track" in error for error in errors))

    def test_unhashable_source_id_is_rejected_without_crashing(self):
        document = example_document()
        document["sources"][0]["id"] = ["not-a-string-id"]
        errors = validate(document)
        self.assertTrue(any("source" in error for error in errors))

    def test_boolean_source_sample_rate_is_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["source_refs"][0]["sample_rate_hz"] = True
        errors = validate(document)
        self.assertTrue(any("sample_rate_hz must be a positive integer" in error for error in errors))

    def test_tempo_map_requires_positive_finite_bpm(self):
        document = example_document()
        document["tempo_map"] = [{"time_ns": 0, "bpm": 0}]
        self.assertTrue(any("bpm must be finite and positive" in error for error in validate(document)))

    def test_tempo_map_timestamps_must_be_strictly_increasing(self):
        document = example_document()
        document["tempo_map"] = [
            {"time_ns": 1_000_000, "bpm": 120},
            {"time_ns": 500_000, "bpm": 130},
        ]
        self.assertTrue(any("tempo_map timestamps must be strictly increasing" in error for error in validate(document)))

    def test_tempo_map_rejects_boolean_and_overflow_timestamps(self):
        document = example_document()
        document["tempo_map"] = [
            {"time_ns": True, "bpm": 120},
            {"time_ns": 2**63, "bpm": 120},
        ]
        self.assertTrue(any("time_ns must be signed int64" in error for error in validate(document)))

    def test_provenance_requires_method_version_and_parameters(self):
        document = example_document()
        document["provenance"][0]["method_version"] = ""
        document["provenance"][0]["parameters"] = []
        errors = validate(document)
        self.assertTrue(any("method_version" in error for error in errors))
        self.assertTrue(any("parameters must be an object" in error for error in errors))

    def test_non_object_event_confidence_is_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["confidence"] = "high"
        self.assertTrue(any("confidence must be an object or null" in error for error in validate(document)))

    def test_pitch_curve_frequency_must_be_positive_and_finite(self):
        document = example_document()
        document["tracks"][0]["events"][0]["pitch_curve"]["points"][0]["frequency_hz"] = 0
        self.assertTrue(any("pitch_curve frequency_hz must be finite and positive" in error for error in validate(document)))

    def test_extremely_large_numeric_pitch_is_rejected_without_crashing(self):
        document = example_document()
        document["tracks"][0]["events"][0]["pitch_cents_a4"] = 10**1000
        self.assertTrue(any("pitch_cents_a4 must be finite" in error for error in validate(document)))

    def test_confidence_outside_declared_zero_to_one_scale_is_rejected(self):
        document = example_document()
        document["tracks"][0]["events"][0]["confidence"]["value"] = 1.5
        self.assertTrue(any("outside declared 0..1 scale" in error for error in validate(document)))


    def test_malformed_provenance_input_refs_are_rejected_without_crashing(self):
        for malformed in (None, 17):
            with self.subTest(input_refs=malformed):
                document = example_document()
                document["provenance"][0]["input_refs"] = malformed
                errors = validate(document)
                self.assertTrue(any("input_refs must be an array" in error for error in errors))

    def test_source_and_provenance_ids_cannot_be_ambiguous(self):
        document = example_document()
        document["sources"][0]["id"] = "analysis-001"
        errors = validate(document)
        self.assertTrue(any("ambiguous across source and provenance" in error for error in errors))

    def test_long_provenance_chain_does_not_depend_on_python_recursion(self):
        document = example_document()
        for index in range(1100):
            current_id = f"stage-{index:04d}"
            next_id = f"stage-{index + 1:04d}" if index < 1099 else "analysis-001"
            document["provenance"].append({
                "id": current_id,
                "method": "processing-stage",
                "method_version": "1",
                "parameters": {},
                "input_refs": [next_id],
            })
        document["tracks"][0]["events"][0]["provenance_refs"] = ["stage-0000"]
        self.assertEqual(validate(document), [])

    def test_malformed_provenance_input_ref_entries_are_rejected_without_crashing(self):
        document = example_document()
        document["provenance"][0]["input_refs"] = ["audio-001", None, {"id": "nested"}]
        errors = validate(document)
        self.assertTrue(any("input_refs must be an array of non-empty strings" in error for error in errors))

    def test_empty_provenance_id_is_not_used_as_a_graph_node(self):
        document = example_document()
        document["provenance"][0]["id"] = ""
        document["provenance"][0]["input_refs"] = [""]
        errors = validate(document)
        self.assertTrue(any("has no non-empty id" in error for error in errors))
        self.assertFalse(any("dependency cycle detected" in error for error in errors))

if __name__ == "__main__":
    unittest.main()
