import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = ROOT / "schemas" / "umem-v0.2-draft.schema.json"
EXAMPLE_PATH = ROOT / "examples" / "umem-v0.2-draft.example.json"


class UmemDraftSmokeTests(unittest.TestCase):
    def test_schema_and_example_are_valid_json_and_share_version(self):
        schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        document = json.loads(EXAMPLE_PATH.read_text(encoding="utf-8"))

        self.assertEqual(schema["$schema"], "https://json-schema.org/draft/2020-12/schema")
        self.assertEqual(schema["$id"], "urn:hms:umem:v0.2-draft")
        self.assertEqual(document["schema_version"], "0.2-draft")
        self.assertIn("noteEvent", schema["$defs"])
        self.assertIn("sourceSpan", schema["$defs"])
        self.assertEqual(schema["$defs"]["timestampNs"]["minimum"], -(2**63))
        self.assertEqual(schema["$defs"]["timestampNs"]["maximum"], 2**63 - 1)
        self.assertEqual(schema["$defs"]["sampleIndex"]["minimum"], 0)
        self.assertEqual(schema["$defs"]["sampleIndex"]["maximum"], 2**63 - 1)

        for required in schema["required"]:
            self.assertIn(required, document)

    def test_all_local_definition_references_resolve(self):
        schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        references = []

        def visit(value):
            if isinstance(value, dict):
                reference = value.get("$ref")
                if isinstance(reference, str) and reference.startswith("#/$defs/"):
                    references.append(reference.removeprefix("#/$defs/"))
                for child in value.values():
                    visit(child)
            elif isinstance(value, list):
                for child in value:
                    visit(child)

        visit(schema)
        for definition in references:
            self.assertIn(definition, schema["$defs"])

    def test_schema_declares_closed_objects_for_contract_envelope(self):
        schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        self.assertFalse(schema["additionalProperties"])
        self.assertFalse(schema["$defs"]["noteEvent"]["additionalProperties"])
        self.assertFalse(schema["$defs"]["sourceSpan"]["additionalProperties"])
        self.assertEqual(schema["$defs"]["pitchCurve"]["properties"]["interpolation"]["const"], "linear")

    def test_example_resolves_audio_and_provenance_references(self):
        document = json.loads(EXAMPLE_PATH.read_text(encoding="utf-8"))
        source_ids = {source["id"] for source in document["sources"]}
        provenance_ids = {item["id"] for item in document["provenance"]}

        for track in document["tracks"]:
            for event in track["events"]:
                self.assertLess(event["start_ns"], event["end_ns"])
                self.assertTrue(set(event["provenance_refs"]).issubset(provenance_ids))
                if event["origin"] == "audio_analysis":
                    self.assertTrue(event["source_refs"])
                for source_ref in event.get("source_refs", []):
                    self.assertIn(source_ref["source_id"], source_ids)
                    self.assertLess(source_ref["start_sample"], source_ref["end_sample"])

                curve = event.get("pitch_curve")
                if curve:
                    times = [point["time_ns"] for point in curve["points"]]
                    self.assertEqual(times, sorted(set(times)))
                    self.assertGreaterEqual(times[0], event["start_ns"])
                    self.assertLessEqual(times[-1], event["end_ns"])

    def test_uncalibrated_confidence_is_not_marked_as_probability(self):
        document = json.loads(EXAMPLE_PATH.read_text(encoding="utf-8"))
        event = document["tracks"][0]["events"][0]
        self.assertFalse(event["confidence"]["calibrated_probability"])


if __name__ == "__main__":
    unittest.main()
