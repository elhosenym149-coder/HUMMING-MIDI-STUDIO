import copy
import unittest

from tools.validate_knowledge_pack import KnowledgePackError, validate_manifest


def record(
    record_id="maqam.test.basic",
    review_state="approved",
    production_eligible=True,
    license_status="verified",
    production_use_allowed=True,
):
    return {
        "record_id": record_id,
        "kind": "maqam_definition",
        "review_state": review_state,
        "production_eligible": production_eligible,
        "confidence": 0.95,
        "provenance": {
            "source_id": "source:test:001",
            "source_uri": "https://example.invalid/source",
            "evidence_note": "Synthetic fixture; not a real musical rule.",
        },
        "license": {
            "status": license_status,
            "spdx_id": "CC0-1.0" if license_status == "verified" else "",
            "production_use_allowed": production_use_allowed,
            "redistribution_allowed": True,
            "attribution_required": False,
        },
        "data": {"name": "Synthetic test record", "degrees_cents": [0, 200, 400]},
        "future_extension": {"preserve_me": True},
    }


def manifest(records=None):
    return {
        "schema_version": "hms.knowledge_pack.manifest.v1",
        "pack_id": "hms.test.synthetic",
        "pack_version": "1.0.0",
        "description": "Synthetic validator fixture only.",
        "source": {
            "repository": "https://example.invalid/maqam-stream-ai",
            "commit": "1234567890abcdef",
            "exporter_version": "test",
        },
        "records": [record()] if records is None else records,
        "future_manifest_field": {"preserve_me": True},
    }


class KnowledgePackValidatorTests(unittest.TestCase):
    def test_approved_verified_record_is_eligible(self):
        item = record()
        self.assertEqual(validate_manifest(manifest([item])), [item])

    def test_research_only_record_is_valid_but_not_eligible(self):
        item = record(review_state="research_only", production_eligible=False)
        self.assertEqual(validate_manifest(manifest([item])), [])

    def test_unknown_license_is_valid_but_not_eligible(self):
        item = record(
            review_state="pending_review",
            production_eligible=False,
            license_status="unknown",
            production_use_allowed=False,
        )
        self.assertEqual(validate_manifest(manifest([item])), [])

    def test_approved_but_unknown_license_cannot_be_eligible(self):
        item = record(license_status="unknown")
        with self.assertRaisesRegex(KnowledgePackError, "verified production-use rights"):
            validate_manifest(manifest([item]))

    def test_research_record_cannot_claim_production_eligibility(self):
        item = record(review_state="research_only")
        with self.assertRaisesRegex(KnowledgePackError, "approved review"):
            validate_manifest(manifest([item]))

    def test_production_use_disallowed_cannot_be_eligible(self):
        item = record(production_use_allowed=False)
        with self.assertRaisesRegex(KnowledgePackError, "verified production-use rights"):
            validate_manifest(manifest([item]))

    def test_duplicate_record_ids_are_rejected(self):
        with self.assertRaisesRegex(KnowledgePackError, "duplicate record_id"):
            validate_manifest(manifest([record(), record()]))

    def test_wrong_schema_version_is_rejected(self):
        doc = manifest()
        doc["schema_version"] = "hms.knowledge_pack.manifest.v0"
        with self.assertRaises(KnowledgePackError):
            validate_manifest(doc)

    def test_missing_provenance_is_rejected(self):
        doc = manifest()
        del doc["records"][0]["provenance"]["source_id"]
        with self.assertRaises(KnowledgePackError):
            validate_manifest(doc)

    def test_unknown_fields_are_tolerated(self):
        doc = manifest()
        doc["records"][0]["data"]["new_future_field"] = {"x": 1}
        eligible = validate_manifest(doc)
        self.assertEqual(eligible[0]["data"]["new_future_field"], {"x": 1})

    def test_manifest_is_not_mutated(self):
        doc = manifest()
        before = copy.deepcopy(doc)
        validate_manifest(doc)
        self.assertEqual(doc, before)

    def test_non_object_root_is_rejected(self):
        with self.assertRaisesRegex(KnowledgePackError, "root must be a JSON object"):
            validate_manifest([])


if __name__ == "__main__":
    unittest.main()
