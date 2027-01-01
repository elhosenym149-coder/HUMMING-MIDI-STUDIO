#!/usr/bin/env python3
"""Validate an HMS Knowledge Pack manifest and enforce its production-use policy.

This tool validates metadata only. It does not import MIDI/audio assets, execute
source code, fetch remote resources, or grant rights that a source license does
not provide. Unknown manifest and record fields are intentionally preserved by
the format and are not rejected by this validator.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator, FormatChecker


SCHEMA_PATH = (
    Path(__file__).resolve().parents[1]
    / "schemas"
    / "knowledge-pack"
    / "knowledge-pack-manifest.schema.json"
)


class KnowledgePackError(ValueError):
    """Raised when a manifest fails schema or policy validation."""


def load_schema(path: Path = SCHEMA_PATH) -> dict[str, Any]:
    try:
        schema = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise KnowledgePackError(f"Cannot read Knowledge Pack schema: {exc}") from exc
    Draft202012Validator.check_schema(schema)
    return schema


def validate_manifest(
    manifest: dict[str, Any],
    schema: dict[str, Any] | None = None,
) -> list[dict[str, Any]]:
    """Return deterministic policy-eligible records after full validation."""
    if not isinstance(manifest, dict):
        raise KnowledgePackError("Manifest root must be a JSON object")

    validator = Draft202012Validator(
        schema or load_schema(), format_checker=FormatChecker()
    )
    errors = sorted(
        validator.iter_errors(manifest),
        key=lambda error: (tuple(str(part) for part in error.absolute_path), error.message),
    )
    if errors:
        details = []
        for error in errors:
            location = "/".join(str(part) for part in error.absolute_path) or "$"
            details.append(f"{location}: {error.message}")
        raise KnowledgePackError("Schema validation failed: " + "; ".join(details))

    records = manifest["records"]
    seen: set[str] = set()
    eligible: list[dict[str, Any]] = []
    for index, record in enumerate(records):
        record_id = record["record_id"]
        if record_id in seen:
            raise KnowledgePackError(
                f"records/{index}/record_id: duplicate record_id {record_id!r}"
            )
        seen.add(record_id)

        license_info = record["license"]
        approved = record["review_state"] == "approved"
        rights_verified = (
            license_info["status"] == "verified"
            and license_info["production_use_allowed"] is True
            and bool(license_info.get("spdx_id") or license_info.get("license_ref"))
        )
        policy_eligible = approved and rights_verified

        if record["production_eligible"] and not policy_eligible:
            raise KnowledgePackError(
                f"records/{index}: production_eligible=true requires approved review "
                "and verified production-use rights with an SPDX id or license_ref"
            )
        if policy_eligible and record["production_eligible"]:
            eligible.append(record)

    return eligible


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path, help="Knowledge Pack manifest JSON")
    parser.add_argument(
        "--require-production-records",
        action="store_true",
        help="Fail unless at least one record is eligible for production use",
    )
    args = parser.parse_args(argv)

    try:
        manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
        eligible = validate_manifest(manifest)
    except (OSError, json.JSONDecodeError, KnowledgePackError) as exc:
        print(f"Knowledge Pack validation failed: {exc}", file=sys.stderr)
        return 2

    summary = {
        "valid": True,
        "pack_id": manifest["pack_id"],
        "pack_version": manifest["pack_version"],
        "records_total": len(manifest["records"]),
        "production_eligible": len(eligible),
        "research_or_nonproduction": len(manifest["records"]) - len(eligible),
    }
    print(json.dumps(summary, ensure_ascii=False, sort_keys=True))
    if args.require_production_records and not eligible:
        print("No production-eligible knowledge records were found.", file=sys.stderr)
        return 3
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
