#!/usr/bin/env python3
"""Reference semantic validator for the review-only UMEM v0.2 draft."""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from typing import Any


def _unique_ids(items: list[dict[str, Any]], label: str, errors: list[str]) -> set[str]:
    ids: set[str] = set()
    for index, item in enumerate(items):
        if not isinstance(item, dict):
            errors.append(f"{label}[{index}] must be an object")
            continue
        item_id = item.get("id")
        if not isinstance(item_id, str) or not item_id:
            errors.append(f"{label}[{index}] has no non-empty id")
            continue
        if item_id in ids:
            errors.append(f"duplicate {label} id: {item_id}")
        ids.add(item_id)
    return ids


def _finite_number(value: Any) -> bool:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return False
    try:
        return math.isfinite(value)
    except (OverflowError, TypeError, ValueError):
        return False


def _int64(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool) and -(2**63) <= value <= 2**63 - 1


def _positive_integer(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool) and value > 0


def _validate_confidence(value: Any, label: str, errors: list[str]) -> None:
    if value is None:
        return
    if not isinstance(value, dict):
        errors.append(f"{label} must be an object or null")
        return
    required = ("kind", "value", "scale", "method", "method_version", "calibrated_probability")
    for field in required:
        if field not in value:
            errors.append(f"{label} requires {field}")
    if value.get("kind") not in ("pitch", "voicing", "onset", "event", "maqam"):
        errors.append(f"{label} kind is unsupported")
    if not _finite_number(value.get("value")):
        errors.append(f"{label} value must be finite")
    if not isinstance(value.get("scale"), str) or not value["scale"]:
        errors.append(f"{label} scale must be a non-empty string")
    for field in ("method", "method_version"):
        if not isinstance(value.get(field), str) or not value[field]:
            errors.append(f"{label} {field} must be a non-empty string")
    calibrated = value.get("calibrated_probability")
    if not isinstance(calibrated, bool):
        errors.append(f"{label} calibrated_probability must be boolean")
    confidence_value = value.get("value")
    if value.get("scale") == "0..1":
        if _finite_number(confidence_value) and not 0.0 <= confidence_value <= 1.0:
            errors.append(f"{label} value is outside declared 0..1 scale")
    if calibrated:
        if value.get("scale") != "0..1":
            errors.append(f"{label} calibrated probability must use scale 0..1")
        if _finite_number(confidence_value) and not 0.0 <= confidence_value <= 1.0:
            errors.append(f"{label} calibrated probability must be within 0..1")

def validate(document: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    if not isinstance(document, dict):
        return ["document must be an object"]

    for key in ("schema_version", "document_id", "timebase", "sources", "tracks", "provenance"):
        if key not in document:
            errors.append(f"missing top-level field: {key}")
    if errors:
        return errors

    if document["schema_version"] != "0.2-draft":
        errors.append("unsupported schema_version; expected 0.2-draft")
    if not isinstance(document["document_id"], str) or not document["document_id"]:
        errors.append("document_id must be a non-empty string")

    timebase = document["timebase"]
    if not isinstance(timebase, dict) or timebase.get("kind") != "integer" or timebase.get("unit") != "nanoseconds":
        errors.append("timebase must use integer nanoseconds")

    sources = document["sources"]
    tracks = document["tracks"]
    provenance = document["provenance"]
    if not all(isinstance(items, list) for items in (sources, tracks, provenance)):
        return errors + ["sources, tracks, and provenance must be arrays"]

    source_ids = _unique_ids(sources, "source", errors)
    provenance_ids = _unique_ids(provenance, "provenance", errors)
    track_ids = _unique_ids(tracks, "track", errors)
    if not tracks:
        errors.append("document must contain at least one track")

    source_by_id = {source["id"]: source for source in sources if isinstance(source, dict) and isinstance(source.get("id"), str)}

    for record in provenance:
        if not isinstance(record, dict):
            continue
        for field in ("method", "method_version"):
            if not isinstance(record.get(field), str) or not record[field]:
                errors.append(f"provenance {record.get('id')} requires non-empty {field}")
        if not isinstance(record.get("parameters"), dict):
            errors.append(f"provenance {record.get('id')} parameters must be an object")
        input_refs = record.get("input_refs", [])
        if not isinstance(input_refs, list) or any(not isinstance(ref, str) or not ref for ref in input_refs):
            errors.append(f"provenance {record.get('id')} input_refs must be an array of non-empty strings")
        else:
            for ref in input_refs:
                if ref not in source_ids and ref not in provenance_ids:
                    errors.append(f"provenance {record.get('id')} references unknown input id: {ref}")
                elif ref == record.get("id"):
                    errors.append(f"provenance {record.get('id')} cannot reference itself as input")

    tempo_map = document.get("tempo_map", [])
    if not isinstance(tempo_map, list):
        errors.append("tempo_map must be an array")
    else:
        tempo_times: list[int] = []
        for index, point in enumerate(tempo_map):
            if not isinstance(point, dict):
                errors.append(f"tempo_map[{index}] must be an object")
                continue
            time_ns = point.get("time_ns")
            bpm = point.get("bpm")
            if not _int64(time_ns):
                errors.append(f"tempo_map[{index}] time_ns must be signed int64 nanoseconds")
            else:
                tempo_times.append(time_ns)
            if not _finite_number(bpm) or bpm <= 0:
                errors.append(f"tempo_map[{index}] bpm must be finite and positive")
        if tempo_times != sorted(set(tempo_times)):
            errors.append("tempo_map timestamps must be strictly increasing")
    # Source and provenance IDs share the same untyped input_refs namespace.
    # Reject collisions rather than allowing a reference to resolve ambiguously.
    ambiguous_ids = source_ids & provenance_ids
    for ambiguous_id in sorted(ambiguous_ids):
        errors.append(f"identifier is ambiguous across source and provenance records: {ambiguous_id}")

    # Provenance may depend on source records or earlier provenance records.
    # Build the graph defensively: malformed input_refs were already diagnosed
    # above and must never make validation raise a TypeError.
    provenance_inputs: dict[str, list[str]] = {}
    for record in provenance:
        if (
            not isinstance(record, dict)
            or not isinstance(record.get("id"), str)
            or record["id"] not in provenance_ids
        ):
            continue
        input_refs = record.get("input_refs", [])
        if not isinstance(input_refs, list):
            continue
        provenance_inputs[record["id"]] = [
            ref for ref in input_refs
            if isinstance(ref, str) and ref in provenance_ids
        ]

    # Iterative three-colour DFS avoids Python recursion limits on long but
    # otherwise valid processing chains.
    visit_state: dict[str, int] = {}  # 0/unseen, 1/visiting, 2/complete
    for root_id in provenance_inputs:
        if visit_state.get(root_id, 0) != 0:
            continue
        visit_state[root_id] = 1
        stack: list[tuple[str, int]] = [(root_id, 0)]
        while stack:
            node_id, next_index = stack[-1]
            dependencies = provenance_inputs.get(node_id, [])
            if next_index >= len(dependencies):
                visit_state[node_id] = 2
                stack.pop()
                continue

            dependency = dependencies[next_index]
            stack[-1] = (node_id, next_index + 1)
            state = visit_state.get(dependency, 0)
            if state == 1:
                errors.append(f"provenance dependency cycle detected at: {dependency}")
            elif state == 0:
                visit_state[dependency] = 1
                stack.append((dependency, 0))

    for source in sources:
        if not isinstance(source, dict):
            errors.append("source entries must be objects")
            continue
        duration_ns = source.get("duration_ns")
        if duration_ns is not None and (not _int64(duration_ns) or duration_ns < 0):
            errors.append(f"source {source.get('id')} duration_ns must be a non-negative signed int64")
        if source.get("type") == "audio":
            if not _positive_integer(source.get("sample_rate_hz")):
                errors.append(f"audio source {source.get('id')} requires positive sample_rate_hz")
            if not _positive_integer(source.get("channels")):
                errors.append(f"audio source {source.get('id')} requires positive channels")

    event_ids: set[str] = set()
    for track in tracks:
        if not isinstance(track, dict):
            errors.append("track entries must be objects")
            continue
        if not isinstance(track.get("id"), str) or track.get("id") not in track_ids:
            continue
        events = track.get("events")
        if not isinstance(events, list):
            errors.append(f"track {track.get('id')} events must be an array")
            continue
        for event in events:
            if not isinstance(event, dict):
                errors.append(f"track {track.get('id')} contains a non-object event")
                continue
            event_id = event.get("id")
            if not isinstance(event_id, str) or not event_id:
                errors.append("note event has no non-empty id")
            elif event_id in event_ids:
                errors.append(f"duplicate event id: {event_id}")
            else:
                event_ids.add(event_id)

            if event.get("type") != "note":
                errors.append(f"event {event_id} has unsupported type")
            if event.get("origin") not in ("audio_analysis", "manual", "generated"):
                errors.append(f"event {event_id} has unsupported origin")
            start = event.get("start_ns")
            end = event.get("end_ns")
            if not _int64(start) or not _int64(end) or start >= end:
                errors.append(f"event {event_id} must satisfy integer start_ns < end_ns")

            pitch = event.get("pitch_cents_a4")
            if not _finite_number(pitch):
                errors.append(f"event {event_id} pitch_cents_a4 must be finite")
            frequency = event.get("frequency_hz")
            if frequency is not None and (not _finite_number(frequency) or frequency <= 0):
                errors.append(f"event {event_id} frequency_hz must be finite and positive")

            _validate_confidence(event.get("confidence"), f"event {event_id} confidence", errors)

            refs = event.get("provenance_refs", [])
            if not isinstance(refs, list) or not refs:
                errors.append(f"event {event_id} requires provenance_refs")
            else:
                for ref in refs:
                    if not isinstance(ref, str) or ref not in provenance_ids:
                        errors.append(f"event {event_id} references unknown provenance id: {ref}")

            source_refs = event.get("source_refs", [])
            if event.get("origin") == "audio_analysis" and not source_refs:
                errors.append(f"audio-derived event {event_id} requires source_refs")
            if not isinstance(source_refs, list):
                errors.append(f"event {event_id} source_refs must be an array")
                source_refs = []
            for source_ref in source_refs:
                if not isinstance(source_ref, dict):
                    errors.append(f"event {event_id} source reference must be an object")
                    continue
                source_id = source_ref.get("source_id")
                if not isinstance(source_id, str):
                    errors.append(f"event {event_id} source reference requires a string source_id")
                    continue
                source = source_by_id.get(source_id)
                if source is None:
                    errors.append(f"event {event_id} references unknown source id: {source_id}")
                    continue
                if source.get("type") != "audio":
                    errors.append(f"event {event_id} audio source span must reference an audio source")
                sample_start = source_ref.get("start_sample")
                sample_end = source_ref.get("end_sample")
                sample_rate = source_ref.get("sample_rate_hz")
                if not _positive_integer(sample_rate):
                    errors.append(f"event {event_id} source span sample_rate_hz must be a positive integer")
                if not _int64(sample_start) or not _int64(sample_end) or sample_start < 0 or sample_end <= sample_start:
                    errors.append(f"event {event_id} source span must satisfy start_sample < end_sample")
                if sample_rate != source.get("sample_rate_hz"):
                    errors.append(f"event {event_id} source span sample rate does not match source")
                duration_ns = source.get("duration_ns")
                if _int64(duration_ns) and duration_ns >= 0 and _int64(sample_end) and _positive_integer(sample_rate):
                    maximum_samples = (duration_ns * sample_rate + 999_999_999) // 1_000_000_000
                    if sample_end > maximum_samples:
                        errors.append(f"event {event_id} source span exceeds source duration")

            curve = event.get("pitch_curve")
            if curve is not None:
                if not isinstance(curve, dict) or curve.get("interpolation") != "linear":
                    errors.append(f"event {event_id} pitch_curve must use linear interpolation")
                else:
                    points = curve.get("points")
                    if not isinstance(points, list) or len(points) < 2:
                        errors.append(f"event {event_id} pitch_curve requires at least two points")
                    else:
                        times = [point.get("time_ns") for point in points if isinstance(point, dict)]
                        if len(times) != len(points) or any(not _int64(t) for t in times):
                            errors.append(f"event {event_id} pitch_curve times must be integer nanoseconds")
                        elif times != sorted(set(times)):
                            errors.append(f"event {event_id} pitch_curve times must be strictly increasing")
                        elif _int64(start) and _int64(end) and (times[0] < start or times[-1] > end):
                            errors.append(f"event {event_id} pitch_curve points must lie within the event")
                        for point in points:
                            if not isinstance(point, dict):
                                continue
                            if not _finite_number(point.get("pitch_cents_a4")):
                                errors.append(f"event {event_id} pitch_curve contains non-finite pitch")
                            point_frequency = point.get("frequency_hz")
                            if point_frequency is not None and (not _finite_number(point_frequency) or point_frequency <= 0):
                                errors.append(f"event {event_id} pitch_curve frequency_hz must be finite and positive")
                            _validate_confidence(point.get("confidence"), f"event {event_id} pitch_curve confidence", errors)

            expression_curves = event.get("expression_curves", [])
            if not isinstance(expression_curves, list):
                errors.append(f"event {event_id} expression_curves must be an array")
                expression_curves = []
            for expression in expression_curves:
                if not isinstance(expression, dict) or expression.get("interpolation") != "linear":
                    errors.append(f"event {event_id} expression curves must use linear interpolation")
                    continue
                if not isinstance(expression.get("parameter"), str) or not expression["parameter"]:
                    errors.append(f"event {event_id} expression curve requires a parameter")
                if not isinstance(expression.get("unit"), str) or not expression["unit"]:
                    errors.append(f"event {event_id} expression curve requires a unit")
                points = expression.get("points")
                if not isinstance(points, list) or len(points) < 2:
                    errors.append(f"event {event_id} expression curve requires at least two points")
                    continue
                times = [point.get("time_ns") for point in points if isinstance(point, dict)]
                valid_times = len(times) == len(points) and all(
                    _int64(t) for t in times
                )
                if not valid_times:
                    errors.append(f"event {event_id} expression curve times must be integer nanoseconds")
                elif times != sorted(set(times)):
                    errors.append(f"event {event_id} expression curve times must be strictly increasing")
                elif _int64(start) and _int64(end) and (times[0] < start or times[-1] > end):
                    errors.append(f"event {event_id} expression curve points must lie within the event")
                for point in points:
                    if isinstance(point, dict) and not _finite_number(point.get("value")):
                        errors.append(f"event {event_id} expression curve contains non-finite value")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("document", type=Path)
    args = parser.parse_args()
    try:
        document = json.loads(args.document.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"UMEM read error: {error}")
        return 2
    errors = validate(document)
    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        return 1
    print("UMEM v0.2 draft semantic checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
