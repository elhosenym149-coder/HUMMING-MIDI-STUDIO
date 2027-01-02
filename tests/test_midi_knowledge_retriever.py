import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

from tools.midi_knowledge_retriever import (
    INDEX_SCHEMA,
    RIGHTS_SCHEMA,
    RetrievalError,
    search_index,
)


class MidiKnowledgeRetrieverTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.source = Path(self.temp.name) / "phrase.mid"
        self.source.write_bytes(b"synthetic-midi-source")
        digest = hashlib.sha256(self.source.read_bytes()).hexdigest()
        self.digest = digest
        self.index = {
            "schema_version": INDEX_SCHEMA,
            "files": [{
                "source": {"name": str(self.source), "sha256": digest},
                "midi": {
                    "tempo_map": [{"tick": 0, "microseconds_per_quarter": 500000}],
                    "meter_map": [{"tick": 0, "numerator": 4, "denominator": 4}],
                },
                "tracks": [{
                    "track_number": 1,
                    "track_name": "Piano phrase",
                    "role_candidate": "monophonic_or_melodic_candidate",
                    "note_count": 64,
                    "pitch_range_midi": [60, 76],
                    "pitch_class_histogram": {"0": 12, "4": 10, "7": 9},
                    "pitch_bend_event_count": 2,
                }],
            }],
        }
        self.query = {
            "role": "monophonic_or_melodic_candidate",
            "tempo_bpm": 120,
            "tempo_tolerance_bpm": 5,
            "meter": (4, 4),
            "pitch_min": 55,
            "pitch_max": 80,
            "minimum_notes": 16,
        }

    def test_unknown_rights_are_excluded_from_production_search(self):
        result = search_index(self.index, self.query, verify_sources=True)
        self.assertEqual(result["match_count"], 0)
        self.assertEqual(result["production_eligible_count"], 0)

    def test_research_mode_returns_match_but_never_marks_it_eligible(self):
        result = search_index(
            self.index, self.query, include_research=True, verify_sources=True
        )
        self.assertEqual(result["match_count"], 1)
        self.assertFalse(result["matches"][0]["production_eligible"])
        self.assertEqual(result["research_only_count"], 1)

    def test_verified_and_approved_rights_allow_production_match(self):
        rights = {
            "schema_version": RIGHTS_SCHEMA,
            "records": {
                self.digest: {
                    "review_state": "approved",
                    "production_eligible": True,
                    "license_status": "verified",
                    "production_use_allowed": True,
                    "spdx_id": "CC0-1.0",
                }
            },
        }
        result = search_index(
            self.index, self.query, rights, verify_sources=True
        )
        self.assertEqual(result["match_count"], 1)
        self.assertTrue(result["matches"][0]["production_eligible"])
        self.assertEqual(result["production_eligible_count"], 1)

    def test_incomplete_rights_do_not_pass_gate(self):
        rights = {
            "schema_version": RIGHTS_SCHEMA,
            "records": {
                self.digest: {
                    "review_state": "approved",
                    "production_eligible": True,
                    "license_status": "unknown",
                    "production_use_allowed": True,
                    "license_ref": "claimed-free",
                }
            },
        }
        result = search_index(
            self.index, self.query, rights,
            include_research=True, verify_sources=True
        )
        self.assertFalse(result["matches"][0]["production_eligible"])

    def test_tempo_and_meter_changes_after_tick_zero_do_not_override_defaults(self):
        altered = json.loads(json.dumps(self.index))
        altered["files"][0]["midi"]["tempo_map"] = [
            {"tick": 480, "microseconds_per_quarter": 1000000}
        ]
        altered["files"][0]["midi"]["meter_map"] = [
            {"tick": 480, "numerator": 3, "denominator": 4}
        ]
        result = search_index(
            altered, self.query, include_research=True, verify_sources=False
        )
        self.assertEqual(result["match_count"], 1)
        self.assertEqual(result["matches"][0]["tempo_bpm"], 120.0)
        self.assertEqual(result["matches"][0]["meter"], [4, 4])

    def test_source_hash_mismatch_is_skipped(self):
        self.source.write_bytes(b"changed-after-indexing")
        result = search_index(
            self.index, self.query, include_research=True, verify_sources=True
        )
        self.assertEqual(result["match_count"], 0)
        self.assertEqual(len(result["errors"]), 1)
        self.assertIn("hash mismatch", result["errors"][0]["error"])

    def test_query_filters_and_limit(self):
        wrong = dict(self.query)
        wrong["tempo_bpm"] = 90
        result = search_index(
            self.index, wrong, include_research=True, verify_sources=False
        )
        self.assertEqual(result["match_count"], 0)
        result = search_index(
            self.index, self.query, include_research=True,
            verify_sources=False, limit=1
        )
        self.assertEqual(len(result["matches"]), 1)

    def test_invalid_index_and_limit_are_rejected(self):
        with self.assertRaises(RetrievalError):
            search_index({"schema_version": "bad", "files": []}, self.query)
        with self.assertRaises(RetrievalError):
            search_index(self.index, self.query, limit=0)

    def test_rights_registry_schema_accepts_empty_template_and_verified_record(self):
        root = Path(__file__).resolve().parents[1]
        schema = json.loads(
            (root / "schemas/knowledge-pack/midi-rights-registry.v1.schema.json")
            .read_text(encoding="utf-8")
        )
        template = json.loads(
            (root / "examples/knowledge-packs/midi-rights-registry-template.json")
            .read_text(encoding="utf-8")
        )
        Draft202012Validator.check_schema(schema)
        validator = Draft202012Validator(schema)
        self.assertEqual(list(validator.iter_errors(template)), [])
        valid = {
            "schema_version": RIGHTS_SCHEMA,
            "records": {
                "a" * 64: {
                    "review_state": "approved",
                    "production_eligible": True,
                    "license_status": "verified",
                    "production_use_allowed": True,
                    "spdx_id": "CC0-1.0",
                }
            },
        }
        self.assertEqual(list(validator.iter_errors(valid)), [])

    def test_rights_registry_schema_rejects_incomplete_production_claim(self):
        root = Path(__file__).resolve().parents[1]
        schema = json.loads(
            (root / "schemas/knowledge-pack/midi-rights-registry.v1.schema.json")
            .read_text(encoding="utf-8")
        )
        validator = Draft202012Validator(schema)
        invalid = {
            "schema_version": RIGHTS_SCHEMA,
            "records": {
                "b" * 64: {
                    "review_state": "approved",
                    "production_eligible": True,
                    "license_status": "unknown",
                    "production_use_allowed": True,
                    "license_ref": "unverified",
                }
            },
        }
        self.assertNotEqual(list(validator.iter_errors(invalid)), [])


if __name__ == "__main__":
    unittest.main()
