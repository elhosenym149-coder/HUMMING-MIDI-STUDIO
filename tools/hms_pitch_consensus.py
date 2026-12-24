#!/usr/bin/env python3
"""Fuse offline pitch-estimator observations without destroying expressive pitch.

Input is a versioned JSON envelope containing one or more model trajectories.
This module deliberately does not download models or run inside a VST3 callback.
Each estimator remains independently inspectable in the output.
"""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from typing import Any


SCHEMA = "hms.pitch_observations.v1"
OUTPUT_SCHEMA = "hms.pitch_consensus.v1"


def _finite_number(value: Any, field: str) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{field} must be numeric")
    result = float(value)
    if not math.isfinite(result):
        raise ValueError(f"{field} must be finite")
    return result


def validate_document(document: dict[str, Any]) -> list[dict[str, Any]]:
    if document.get("schema_version") != SCHEMA:
        raise ValueError(f"Expected schema_version {SCHEMA}")
    estimators = document.get("estimators")
    if not isinstance(estimators, list) or not estimators:
        raise ValueError("estimators must be a non-empty array")
    normalized = []
    ids: set[str] = set()
    for estimator in estimators:
        if not isinstance(estimator, dict):
            raise ValueError("Each estimator must be an object")
        model_id = estimator.get("model_id")
        if not isinstance(model_id, str) or not model_id.strip() or model_id in ids:
            raise ValueError("model_id must be non-empty and unique")
        ids.add(model_id)
        weight = _finite_number(estimator.get("weight", 1.0), "weight")
        if weight <= 0:
            raise ValueError("weight must be positive")
        frames = estimator.get("frames")
        if not isinstance(frames, list):
            raise ValueError(f"{model_id}: frames must be an array")
        previous = -1
        clean_frames = []
        for frame in frames:
            if not isinstance(frame, dict):
                raise ValueError(f"{model_id}: frame must be an object")
            timestamp = frame.get("time_ns")
            if isinstance(timestamp, bool) or not isinstance(timestamp, int) or timestamp < 0 or timestamp <= previous:
                raise ValueError(f"{model_id}: time_ns must be strictly increasing non-negative integers")
            previous = timestamp
            voiced = frame.get("voiced")
            if not isinstance(voiced, bool):
                raise ValueError(f"{model_id}: voiced must be boolean")
            hz = frame.get("f0_hz")
            confidence = _finite_number(frame.get("confidence"), "confidence")
            if not 0.0 <= confidence <= 1.0:
                raise ValueError("confidence must be in [0, 1]")
            if voiced:
                hz = _finite_number(hz, "f0_hz")
                if hz <= 0:
                    raise ValueError("voiced f0_hz must be positive")
            elif hz is not None:
                raise ValueError("unvoiced frames must have f0_hz=null")
            clean_frames.append({"time_ns": timestamp, "voiced": voiced, "f0_hz": hz,
                                 "confidence": confidence})
        normalized.append({"model_id": model_id, "weight": weight, "frames": clean_frames})
    return normalized


def _weighted_median(items: list[tuple[float, float]]) -> float:
    ordered = sorted(items)
    half = sum(weight for _, weight in ordered) / 2.0
    cumulative = 0.0
    for value, weight in ordered:
        cumulative += weight
        if cumulative >= half:
            return value
    return ordered[-1][0]


def fuse(document: dict[str, Any], tolerance_ns: int = 15_000_000,
         min_voiced_models: int = 1) -> dict[str, Any]:
    if isinstance(tolerance_ns, bool) or not isinstance(tolerance_ns, int) or tolerance_ns < 0:
        raise ValueError("tolerance_ns must be a non-negative integer")
    estimators = validate_document(document)
    if isinstance(min_voiced_models, bool) or not isinstance(min_voiced_models, int) or not 1 <= min_voiced_models <= len(estimators):
        raise ValueError("min_voiced_models must be between 1 and estimator count")

    # Use the first estimator's timestamps as the reference clock. Nearest samples
    # from each other estimator are matched at most once per reference frame.
    reference = estimators[0]["frames"]
    used: dict[str, set[int]] = {e["model_id"]: set() for e in estimators}
    fused_frames = []
    for ref in reference:
        observations = []
        raw = []
        for estimator in estimators:
            candidates = [
                (abs(frame["time_ns"] - ref["time_ns"]), index, frame)
                for index, frame in enumerate(estimator["frames"])
                if index not in used[estimator["model_id"]]
                and abs(frame["time_ns"] - ref["time_ns"]) <= tolerance_ns
            ]
            if not candidates:
                continue
            _, index, frame = min(candidates, key=lambda item: (item[0], item[2]["time_ns"]))
            used[estimator["model_id"]].add(index)
            raw.append({"model_id": estimator["model_id"], **frame})
            if frame["voiced"] and frame["confidence"] > 0:
                cents = 1200.0 * math.log2(frame["f0_hz"] / 440.0)
                observations.append((cents, estimator["weight"] * frame["confidence"]))
        voiced = len(observations) >= min_voiced_models
        if voiced:
            consensus_cents = _weighted_median(observations)
            consensus_hz = 440.0 * (2.0 ** (consensus_cents / 1200.0))
            spread = max(value for value, _ in observations) - min(value for value, _ in observations)
            confidence = min(1.0, sum(weight for _, weight in observations) /
                             sum(e["weight"] for e in estimators))
        else:
            consensus_cents = consensus_hz = spread = None
            confidence = 0.0
        fused_frames.append({
            "time_ns": ref["time_ns"], "voiced": voiced, "f0_hz": consensus_hz,
            "pitch_cents_a4": consensus_cents, "confidence": confidence,
            "model_count": len(observations), "pitch_spread_cents": spread,
            "observations": raw,
        })
    return {
        "schema_version": OUTPUT_SCHEMA,
        "method": "confidence_weighted_median_cents",
        "reference_model_id": estimators[0]["model_id"],
        "tolerance_ns": tolerance_ns,
        "min_voiced_models": min_voiced_models,
        "frames": fused_frames,
        "notes": [
            "Raw estimator observations are retained per frame.",
            "No temporal smoothing, pitch quantization, vibrato removal, or maqam correction is applied.",
            "Confidence is a weighted support score, not a calibrated probability.",
            "Unmatched estimator frames are omitted from the reference timeline; use aligned model exports for diagnostics."
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--tolerance-ms", type=float, default=15.0)
    parser.add_argument("--min-voiced-models", type=int, default=1)
    args = parser.parse_args()
    try:
        tolerance = _finite_number(args.tolerance_ms, "tolerance-ms")
        if tolerance < 0:
            raise ValueError("tolerance-ms must be non-negative")
        source = json.loads(args.input.read_text(encoding="utf-8"))
        result = fuse(source, int(round(tolerance * 1_000_000)), args.min_voiced_models)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2, allow_nan=False) + "\n", encoding="utf-8")
    except (OSError, json.JSONDecodeError, TypeError, ValueError) as error:
        raise SystemExit(f"Pitch consensus failed: {error}") from error
    print(json.dumps({"frames": len(result["frames"]), "schema_version": OUTPUT_SCHEMA}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
