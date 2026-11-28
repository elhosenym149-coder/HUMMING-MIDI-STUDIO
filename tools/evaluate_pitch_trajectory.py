#!/usr/bin/env python3
"""Evaluate a pitch trajectory against frame-aligned ground-truth CSV annotations."""

from __future__ import annotations

import argparse
import csv
import json
import math
import statistics
from pathlib import Path
from typing import Any

_INT64_MIN = -(2**63)
_INT64_MAX = 2**63 - 1


def require_timestamp(value: Any, context: str) -> int:
    # bool is an int subclass in Python, but is never a valid timestamp.
    if isinstance(value, bool) or not isinstance(value, int):
        raise ValueError(f"{context} timestamp must be an integer nanosecond value")
    if not _INT64_MIN <= value <= _INT64_MAX:
        raise ValueError(f"{context} timestamp is outside signed int64 range")
    return value


def parse_bool(value: Any) -> bool:
    if not isinstance(value, str):
        raise ValueError("Voiced value must be a non-empty string")
    normalized = value.strip().lower()
    if normalized in ("1", "true", "yes", "voiced"):
        return True
    if normalized in ("0", "false", "no", "unvoiced"):
        return False
    raise ValueError(f"Invalid voiced value: {value}")


def require_frequency(value: Any, context: str) -> float:
    if isinstance(value, bool):
        raise ValueError(f"{context} frequency must be a positive finite number")
    try:
        frequency = float(value)
    except (OverflowError, TypeError, ValueError) as error:
        raise ValueError(f"{context} frequency must be a positive finite number") from error
    if not math.isfinite(frequency) or frequency <= 0.0:
        raise ValueError(f"{context} frequency must be a positive finite number")
    return frequency


def load_ground_truth(path: Path) -> dict[int, dict[str, Any]]:
    records: dict[int, dict[str, Any]] = {}
    previous_timestamp: int | None = None
    with path.open("r", encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        required = {"time_ns", "voiced", "f0_hz"}
        if not required.issubset(set(reader.fieldnames or [])):
            raise ValueError("Ground-truth CSV requires time_ns,voiced,f0_hz columns")
        for row in reader:
            raw_time = row.get("time_ns")
            if not isinstance(raw_time, str) or not raw_time.strip():
                raise ValueError("Ground-truth time_ns must be a non-empty integer string")
            try:
                parsed_time = int(raw_time)
            except ValueError as error:
                raise ValueError(f"Invalid ground-truth time_ns: {raw_time}") from error
            time_ns = require_timestamp(parsed_time, "Ground-truth")
            if time_ns in records:
                raise ValueError(f"Duplicate ground-truth timestamp: {time_ns}")
            if previous_timestamp is not None and time_ns <= previous_timestamp:
                raise ValueError("Ground-truth timestamps must be strictly increasing")
            previous_timestamp = time_ns
            voiced = parse_bool(row["voiced"])
            raw_frequency = row.get("f0_hz")
            if raw_frequency is None:
                raise ValueError(f"Ground-truth frame at {time_ns} is missing f0_hz")
            raw_frequency = raw_frequency.strip()
            f0_hz = require_frequency(raw_frequency, f"Ground-truth frame at {time_ns}") if raw_frequency else None
            if voiced and f0_hz is None:
                raise ValueError(f"Voiced ground-truth frame at {time_ns} requires positive finite f0_hz")
            if not voiced and f0_hz is not None:
                raise ValueError(f"Unvoiced ground-truth frame at {time_ns} must have empty f0_hz")
            records[time_ns] = {"voiced": voiced, "f0_hz": f0_hz}
    return records


def evaluate(trajectory: dict[str, Any], ground_truth: dict[int, dict[str, Any]],
             gross_error_threshold_cents: float = 50.0) -> dict[str, Any]:
    if not isinstance(trajectory, dict):
        raise ValueError("Trajectory document must be an object")
    frames = trajectory.get("frames")
    if not isinstance(frames, list):
        raise ValueError("Trajectory must contain a frames array")

    if isinstance(gross_error_threshold_cents, bool) or not isinstance(gross_error_threshold_cents, (int, float)):
        raise ValueError("Gross error threshold must be a finite non-negative number")
    try:
        threshold_is_finite = math.isfinite(gross_error_threshold_cents)
    except (OverflowError, TypeError, ValueError):
        threshold_is_finite = False
    if not threshold_is_finite or gross_error_threshold_cents < 0.0:
        raise ValueError("Gross error threshold must be a finite non-negative number")

    validated_truth: dict[int, dict[str, Any]] = {}
    for raw_time, raw_truth in ground_truth.items():
        time_ns = require_timestamp(raw_time, "Ground-truth")
        if not isinstance(raw_truth, dict) or not isinstance(raw_truth.get("voiced"), bool):
            raise ValueError(f"Ground-truth frame at {time_ns} requires a boolean voiced value")
        voiced = raw_truth["voiced"]
        frequency = raw_truth.get("f0_hz")
        if voiced:
            frequency = require_frequency(frequency, f"Ground-truth frame at {time_ns}")
        elif frequency is not None:
            raise ValueError(f"Unvoiced ground-truth frame at {time_ns} must have null f0_hz")
        validated_truth[time_ns] = {"voiced": voiced, "f0_hz": frequency}

    tp = fp = fn = tn = 0
    unmatched = 0
    matched_timestamps: set[int] = set()
    seen_prediction_timestamps: set[int] = set()
    previous_prediction_timestamp: int | None = None
    absolute_errors: list[float] = []
    octave_errors = 0
    gross_errors = 0

    for frame in frames:
        if not isinstance(frame, dict):
            raise ValueError("Every trajectory frame must be an object")
        time_ns = require_timestamp(frame.get("time_ns"), "Prediction")
        if time_ns in seen_prediction_timestamps:
            raise ValueError(f"Duplicate prediction timestamp: {time_ns}")
        if previous_prediction_timestamp is not None and time_ns <= previous_prediction_timestamp:
            raise ValueError("Prediction timestamps must be strictly increasing")
        previous_prediction_timestamp = time_ns
        seen_prediction_timestamps.add(time_ns)
        if not isinstance(frame.get("voiced"), bool):
            raise ValueError(f"Predicted frame at {time_ns} requires a boolean voiced value")
        predicted_voiced = frame["voiced"]
        predicted_frequency = frame.get("f0_hz")
        if predicted_voiced:
            predicted_frequency = require_frequency(predicted_frequency, f"Predicted frame at {time_ns}")
        elif predicted_frequency is not None:
            raise ValueError(f"Unvoiced predicted frame at {time_ns} must have null f0_hz")

        truth = validated_truth.get(time_ns)
        if truth is None:
            unmatched += 1
            continue
        matched_timestamps.add(time_ns)
        actual_voiced = truth["voiced"]
        if predicted_voiced and actual_voiced:
            tp += 1
            actual_hz = truth["f0_hz"]
            error = 1200.0 * (math.log2(predicted_frequency) - math.log2(actual_hz))
            absolute_error = abs(error)
            absolute_errors.append(absolute_error)
            if absolute_error > gross_error_threshold_cents:
                gross_errors += 1
            if abs(absolute_error - 1200.0) <= 50.0:
                octave_errors += 1
        elif predicted_voiced and not actual_voiced:
            fp += 1
        elif not predicted_voiced and actual_voiced:
            fn += 1
        else:
            tn += 1

    precision = tp / (tp + fp) if tp + fp else 0.0
    recall = tp / (tp + fn) if tp + fn else 0.0
    f1 = 2.0 * precision * recall / (precision + recall) if precision + recall else 0.0
    return {
        "matched_frames": tp + fp + fn + tn,
        "unmatched_prediction_frames": unmatched,
        "unmatched_ground_truth_frames": len(validated_truth) - len(matched_timestamps),
        "voicing": {
            "true_positive": tp,
            "false_positive": fp,
            "false_negative": fn,
            "true_negative": tn,
            "precision": precision,
            "recall": recall,
            "f1": f1,
        },
        "pitch": {
            "voiced_comparison_frames": len(absolute_errors),
            "median_absolute_error_cents": statistics.median(absolute_errors) if absolute_errors else None,
            "mean_absolute_error_cents": statistics.mean(absolute_errors) if absolute_errors else None,
            "gross_error_threshold_cents": gross_error_threshold_cents,
            "gross_pitch_error_count": gross_errors,
            "gross_pitch_error_rate": gross_errors / len(absolute_errors) if absolute_errors else None,
            "octave_error_count": octave_errors,
            "octave_error_rate": octave_errors / len(absolute_errors) if absolute_errors else None,
        },
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trajectory-json", type=Path, required=True)
    parser.add_argument("--ground-truth-csv", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=None)
    parser.add_argument("--gross-error-threshold-cents", type=float, default=50.0)
    args = parser.parse_args()

    try:
        trajectory = json.loads(args.trajectory_json.read_text(encoding="utf-8"))
        if not isinstance(trajectory, dict):
            raise ValueError("Trajectory document must be a JSON object")
        ground_truth = load_ground_truth(args.ground_truth_csv)
        report = evaluate(trajectory, ground_truth, args.gross_error_threshold_cents)
    except (OSError, json.JSONDecodeError, KeyError, TypeError, ValueError) as error:
        raise SystemExit(f"Pitch evaluation failed: {error}") from error

    report["estimator"] = trajectory.get("estimator", "unspecified")
    fixture_id = trajectory.get("fixture_id")
    if not isinstance(fixture_id, str) or not fixture_id:
        fixture_id = args.trajectory_json.stem.removesuffix(".trajectory")
    report["fixture_id"] = fixture_id
    serialized = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(serialized, encoding="utf-8")
    print(serialized, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
