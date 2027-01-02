#!/usr/bin/env python3
"""Search a user-created HMS MIDI index without downloading or modifying sources.

Production use is denied unless a separate local rights registry explicitly
records verified license evidence and approved review state.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path
from typing import Any


INDEX_SCHEMA = "hms.midi_knowledge_index.v1"
RIGHTS_SCHEMA = "hms.midi_rights_registry.v1"


class RetrievalError(ValueError):
    """Raised when an index or rights registry is malformed."""


def _eligible(rights: dict[str, Any]) -> bool:
    if not isinstance(rights, dict):
        return False
    license_ok = (
        rights.get("license_status") == "verified"
        and rights.get("production_use_allowed") is True
        and bool(rights.get("spdx_id") or rights.get("license_ref"))
    )
    return (
        rights.get("review_state") == "approved"
        and rights.get("production_eligible") is True
        and license_ok
    )


def _tempo_bpm(midi: dict[str, Any]) -> float:
    events = midi.get("tempo_map") or []
    event_at_zero = next((event for event in events if event.get("tick") == 0), None)
    if event_at_zero is None:
        return 120.0
    micros = event_at_zero.get("microseconds_per_quarter", 500000)
    return 60_000_000.0 / micros if isinstance(micros, int) and micros > 0 else 120.0


def _meter(midi: dict[str, Any]) -> tuple[int, int]:
    events = midi.get("meter_map") or []
    event = next((item for item in events if item.get("tick") == 0), None)
    if event is None:
        return (4, 4)
    return (int(event.get("numerator", 4)), int(event.get("denominator", 4)))


def _score_track(track: dict[str, Any], midi: dict[str, Any],
                 query: dict[str, Any]) -> tuple[int, list[str]] | None:
    score = 0
    reasons: list[str] = []
    role = query.get("role")
    if role:
        if track.get("role_candidate") != role:
            return None
        score += 100
        reasons.append("role candidate matches")

    target_tempo = query.get("tempo_bpm")
    if target_tempo is not None:
        actual = _tempo_bpm(midi)
        tolerance = float(query.get("tempo_tolerance_bpm", 12.0))
        difference = abs(actual - float(target_tempo))
        if difference > tolerance:
            return None
        score += max(0, int(40 - difference * 3))
        reasons.append(f"tempo candidate {actual:.1f} BPM")

    target_meter = query.get("meter")
    if target_meter:
        actual_meter = _meter(midi)
        if tuple(target_meter) != actual_meter:
            return None
        score += 30
        reasons.append(f"meter {actual_meter[0]}/{actual_meter[1]}")

    pitch_range = track.get("pitch_range_midi")
    if query.get("pitch_min") is not None or query.get("pitch_max") is not None:
        if not pitch_range:
            return None
        low = int(query.get("pitch_min", 0))
        high = int(query.get("pitch_max", 127))
        if pitch_range[1] < low or pitch_range[0] > high:
            return None
        overlap = max(0, min(pitch_range[1], high) - max(pitch_range[0], low))
        score += min(25, 5 + overlap)
        reasons.append(f"pitch range {pitch_range[0]}–{pitch_range[1]} MIDI")

    min_notes = int(query.get("minimum_notes", 0))
    if track.get("note_count", 0) < min_notes:
        return None
    score += min(10, int(track.get("note_count", 0) / 16))
    if track.get("pitch_bend_event_count", 0):
        reasons.append("contains pitch-bend evidence (curve not decoded)")
    return score, reasons


def search_index(
    index: dict[str, Any],
    query: dict[str, Any],
    rights_registry: dict[str, Any] | None = None,
    *,
    include_research: bool = False,
    verify_sources: bool = True,
    limit: int = 20,
) -> dict[str, Any]:
    if not isinstance(index, dict) or index.get("schema_version") != INDEX_SCHEMA:
        raise RetrievalError("unsupported or invalid MIDI index schema")
    if limit < 1 or limit > 200:
        raise RetrievalError("limit must be between 1 and 200")
    if rights_registry is not None and rights_registry.get("schema_version") != RIGHTS_SCHEMA:
        raise RetrievalError("unsupported rights registry schema")

    rights_records = (rights_registry or {}).get("records", {})
    if not isinstance(rights_records, dict):
        raise RetrievalError("rights registry records must be an object")

    matches: list[dict[str, Any]] = []
    errors: list[dict[str, str]] = []
    files = index.get("files", [])
    if not isinstance(files, list):
        raise RetrievalError("index files must be an array")

    for entry in files:
        if not isinstance(entry, dict) or "duplicate_of" in entry:
            continue
        if not isinstance(entry, dict):
            errors.append({"path": "", "error": "malformed file index entry skipped"})
            continue
        source = entry.get("source") or {}
        if not isinstance(source, dict):
            errors.append({"path": "", "error": "malformed source metadata skipped"})
            continue
        digest = source.get("sha256", "")
        path_text = source.get("name", "")
        if not isinstance(path_text, str):
            errors.append({"path": "", "error": "source path is not a string"})
            continue
        rights = rights_records.get(digest, {})
        eligible = _eligible(rights)
        if not eligible and not include_research:
            continue

        if verify_sources:
            path = Path(path_text).expanduser()
            try:
                actual_hash = hashlib.sha256(path.read_bytes()).hexdigest()
            except OSError as exc:
                errors.append({"path": path_text, "error": f"source unavailable: {exc}"})
                continue
            if not digest or actual_hash != digest:
                errors.append({"path": path_text, "error": "source hash mismatch; stale index entry skipped"})
                continue

        midi = entry.get("midi") or {}
        tracks = entry.get("tracks", [])
        if not isinstance(tracks, list):
            errors.append({"path": path_text, "error": "track metadata is not an array"})
            continue
        for track in tracks:
            if not isinstance(track, dict):
                continue
            scored = _score_track(track, midi, query)
            if scored is None:
                continue
            score, reasons = scored
            matches.append({
                "source_path": path_text,
                "sha256": digest,
                "track_number": track.get("track_number"),
                "track_name": track.get("track_name", ""),
                "role_candidate": track.get("role_candidate", "unknown"),
                "note_count": track.get("note_count", 0),
                "pitch_range_midi": track.get("pitch_range_midi"),
                "tempo_bpm": round(_tempo_bpm(midi), 3),
                "meter": list(_meter(midi)),
                "score": score,
                "reasons": reasons,
                "production_eligible": eligible,
                "review_state": rights.get("review_state", "unknown"),
                "license_status": rights.get("license_status", "unknown"),
                "license_ref": rights.get("license_ref") or rights.get("spdx_id"),
            })

    matches.sort(key=lambda item: (
        -item["score"], item["source_path"].casefold(),
        item["track_number"] if item["track_number"] is not None else -1
    ))
    return {
        "schema_version": "hms.midi_pattern_search_results.v1",
        "matches": matches[:limit],
        "match_count": len(matches),
        "production_eligible_count": sum(1 for item in matches if item["production_eligible"]),
        "research_only_count": sum(1 for item in matches if not item["production_eligible"]),
        "errors": errors,
        "warning": (
            "Research-only matches are for inspection only and must not drive production generation."
            if include_research else
            "Only records with explicit verified rights and approved review state are returned."
        ),
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("index", type=Path, help="MIDI index JSON created by midi_knowledge_indexer.py")
    parser.add_argument("--rights-registry", type=Path, help="Optional manually reviewed local rights registry JSON")
    parser.add_argument("--role", help="Exact role_candidate value to match")
    parser.add_argument("--tempo", type=float, dest="tempo_bpm")
    parser.add_argument("--tempo-tolerance", type=float, default=12.0)
    parser.add_argument("--meter", help="Meter such as 4/4 or 6/8")
    parser.add_argument("--pitch-min", type=int)
    parser.add_argument("--pitch-max", type=int)
    parser.add_argument("--minimum-notes", type=int, default=0)
    parser.add_argument("--include-research", action="store_true")
    parser.add_argument("--no-verify-sources", action="store_true")
    parser.add_argument("--limit", type=int, default=20)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args(argv)

    try:
        index = json.loads(args.index.read_text(encoding="utf-8"))
        rights = json.loads(args.rights_registry.read_text(encoding="utf-8")) if args.rights_registry else None
        query: dict[str, Any] = {
            "role": args.role,
            "tempo_bpm": args.tempo_bpm,
            "tempo_tolerance_bpm": args.tempo_tolerance,
            "pitch_min": args.pitch_min,
            "pitch_max": args.pitch_max,
            "minimum_notes": args.minimum_notes,
        }
        if args.meter:
            parts = args.meter.split("/")
            if len(parts) != 2:
                raise RetrievalError("meter must look like 4/4")
            query["meter"] = (int(parts[0]), int(parts[1]))
        result = search_index(
            index, query, rights,
            include_research=args.include_research,
            verify_sources=not args.no_verify_sources,
            limit=args.limit,
        )
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(
            json.dumps(result, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
    except (OSError, json.JSONDecodeError, ValueError, RetrievalError) as exc:
        print(f"MIDI knowledge retrieval failed: {exc}", file=sys.stderr)
        return 2

    print(json.dumps({
        "matches": len(result["matches"]),
        "production_eligible": result["production_eligible_count"],
        "research_only": result["research_only_count"],
        "source_errors": len(result["errors"]),
        "output": str(args.output),
    }, ensure_ascii=False, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
