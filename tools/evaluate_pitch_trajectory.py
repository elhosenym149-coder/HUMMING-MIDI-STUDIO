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


def parse_bool(value: str) -> bool:
    normalized = value.strip().lower()
    if normalized in ("1", "true", "yes", "voiced"):
        return True
    if normalized in ("0", "false", "no", "unvoiced"):
        return False
    raise ValueError(f"Invalid voiced value: {value}")


def load_ground_truth(path: Path) -> dict[int, dict[str, Any]]:
    records: dict[int, dict[str, Any]] = {}
    with path.open("r", encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        required = {"time_ns", "voiced", "f0_hz"}
        if not required.issubset(set(reader.fieldnames or [])):
            raise ValueError("Ground-truth CSV requires time_ns,voiced,f0_hz columns")
        for row in reader:
            time_ns = int(row["time_ns"])
            if time_ns in records:
                raise ValueError(f"Duplicate ground-truth timestamp: {time_ns}")
            voiced = parse_bool(row["voiced"])
            f0_hz = float(row["f0_hz"]) if row["f0_hz"].strip() else None
            if voiced and (f0_hz is None or not math.isfinite(f0_hz) or f0_hz <= 0.0):
                raise ValueError(f"Voiced ground-truth frame at {time_ns} requires positive finite f0_hz")
            records[time_ns] = {"voiced": voiced, "f0_hz": f0_hz}
    return records


def evaluate(trajectory: dict[str, Any], ground_truth: dict[int, dict[str, Any]],
             gross_error_threshold_cents: float = 50.0) -> dict[str, Any]:
    frames = trajectory.get("frames")
    if not isinstance(frames, list):
        raise ValueError("Trajectory must contain a frames array")

    if not math.isfinite(gross_error_threshold_cents) or gross_error_threshold_cents < 0.0:
        raise ValueError("Gross error threshold must be finite and non-negative")

    tp = fp = fn = tn = 0
    unmatched = 0
    matched_timestamps: set[int] = set()
    seen_prediction_timestamps: set[int] = set()
    absolute_errors: list[float] = []
    octave_errors = 0
    gross_errors = 0

    for frame in frames:
        time_ns = int(frame["time_ns"])
        if time_ns in seen_prediction_timestamps:
            raise ValueError(f"Duplicate prediction timestamp: {time_ns}")
        seen_prediction_timestamps.add(time_ns)
        truth = ground_truth.get(time_ns)
        if truth is None:
            unmatched += 1
            continue
        matched_timestamps.add(time_ns)
        predicted_voiced = bool(frame["voiced"])
        actual_voiced = bool(truth["voiced"])
        if predicted_voiced and actual_voiced:
            tp += 1
            predicted_hz = float(frame["f0_hz"])
            actual_hz = float(truth["f0_hz"])
            if not math.isfinite(predicted_hz) or predicted_hz <= 0.0:
                raise ValueError(f"Predicted voiced frame at {time_ns} has invalid f0_hz")
            error = 1200.0 * math.log2(predicted_hz / actual_hz)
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
        "unmatched_ground_truth_frames": len(ground_truth) - len(matched_timestamps),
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
        ground_truth = load_ground_truth(args.ground_truth_csv)
        report = evaluate(trajectory, ground_truth, args.gross_error_threshold_cents)
    except (OSError, json.JSONDecodeError, KeyError, TypeError, ValueError) as error:
        raise SystemExit(f"Pitch evaluation failed: {error}") from error

    report["estimator"] = trajectory.get("estimator", "unspecified")
    report["fixture_id"] = trajectory.get("fixture_id", args.trajectory_json.stem)
    serialized = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(serialized, encoding="utf-8")
    print(serialized, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
