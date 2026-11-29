#!/usr/bin/env python3
"""Segment experimental pitch trajectories into uncommitted note hypotheses."""

from __future__ import annotations

import argparse
import json
import math
import statistics
from pathlib import Path
from typing import Any


def segment_trajectory(
    trajectory: dict[str, Any],
    max_unvoiced_gap_ms: float = 30.0,
    minimum_voiced_frames: int = 3,
    pitch_step_threshold_cents: float = 40.0,
    pitch_context_frames: int = 3,
) -> dict[str, Any]:
    source = trajectory["source"]
    sample_rate = int(source["sample_rate_hz"])
    sample_count = int(source["sample_count"])
    frame_size = int(trajectory["frame_size_samples"])
    frames = trajectory["frames"]
    max_gap_ns = int(max_unvoiced_gap_ms * 1_000_000)
    source_duration_ns = sample_count * 1_000_000_000 // sample_rate
    frame_duration_ns = frame_size * 1_000_000_000 // sample_rate

    if not math.isfinite(max_unvoiced_gap_ms) or max_unvoiced_gap_ms < 0.0:
        raise ValueError("Maximum unvoiced gap must be finite and non-negative")
    if minimum_voiced_frames < 1 or pitch_context_frames < 2:
        raise ValueError("Minimum voiced frames must be >= 1 and pitch context must be >= 2")
    if not math.isfinite(pitch_step_threshold_cents) or pitch_step_threshold_cents <= 0.0:
        raise ValueError("Pitch-step threshold must be finite and positive")

    hypotheses: list[dict[str, Any]] = []
    current: list[dict[str, Any]] = []

    def is_confirmed_pitch_step(group: list[dict[str, Any]], index: int) -> bool:
        if len(group) < max(minimum_voiced_frames, pitch_context_frames * 2):
            return False
        upcoming = frames[index:index + pitch_context_frames]
        if len(upcoming) < pitch_context_frames:
            return False
        if any(not item.get("voiced") or item.get("f0_hz") is None for item in upcoming):
            return False
        if any(
            int(right["time_ns"]) - int(left["time_ns"]) > max_gap_ns
            for left, right in zip(upcoming, upcoming[1:])
        ):
            return False
        left_cents = [
            1200.0 * math.log2(float(item["f0_hz"]) / 440.0)
            for item in group[-pitch_context_frames:]
        ]
        right_cents = [
            1200.0 * math.log2(float(item["f0_hz"]) / 440.0)
            for item in upcoming
        ]
        pitch_step = abs(statistics.median(right_cents) - statistics.median(left_cents))
        return pitch_step >= pitch_step_threshold_cents

    def commit_group(group: list[dict[str, Any]]) -> None:
        if len(group) < minimum_voiced_frames:
            return
        frequencies = [float(frame["f0_hz"]) for frame in group]
        cents = [1200.0 * math.log2(value / 440.0) for value in frequencies]
        confidences = [float(frame["confidence"]) for frame in group]
        first = group[0]
        last = group[-1]
        start_sample = int(first["start_sample"])
        end_sample = min(sample_count, int(last["start_sample"]) + frame_size)
        start_ns = int(first["time_ns"])
        end_ns = min(source_duration_ns, int(last["time_ns"]) + frame_duration_ns)

        hypotheses.append({
            "id": f"hypothesis-{len(hypotheses) + 1:04d}",
            "status": "uncommitted_hypothesis",
            "start_ns": start_ns,
            "end_ns": end_ns,
            "median_f0_hz": statistics.median(frequencies),
            "median_pitch_cents_a4": statistics.median(cents),
            "median_confidence": statistics.median(confidences),
            "voiced_frame_count": len(group),
            "source_span": {
                "start_sample": start_sample,
                "end_sample": end_sample,
                "sample_rate_hz": sample_rate,
            },
            "pitch_curve": [
                {
                    "time_ns": int(frame["time_ns"]),
                    "frequency_hz": float(frame["f0_hz"]),
                    "pitch_cents_a4": 1200.0 * math.log2(float(frame["f0_hz"]) / 440.0),
                    "confidence": float(frame["confidence"]),
                }
                for frame in group
            ],
        })

    for index, frame in enumerate(frames):
        if frame.get("voiced") and frame.get("f0_hz") is not None:
            if current and int(frame["time_ns"]) - int(current[-1]["time_ns"]) > max_gap_ns:
                commit_group(current)
                current = []
            elif current and is_confirmed_pitch_step(current, index):
                commit_group(current)
                current = []
            current.append(frame)
        elif current and int(frame["time_ns"]) - int(current[-1]["time_ns"]) > max_gap_ns:
            commit_group(current)
            current = []

    if current:
        commit_group(current)

    return {
        "schema_version": "hms.note_hypotheses.experimental.v0",
        "source": {
            "sample_rate_hz": sample_rate,
            "sample_count": sample_count,
            "duration_ns": source_duration_ns,
        },
        "method": {
            "id": "voiced-run-and-pitch-step-segmenter",
            "version": "0.2.0",
            "max_unvoiced_gap_ms": max_unvoiced_gap_ms,
            "minimum_voiced_frames": minimum_voiced_frames,
            "pitch_step_threshold_cents": pitch_step_threshold_cents,
            "pitch_context_frames": pitch_context_frames,
        },
        "hypotheses": hypotheses,
        "limitations": [
            "Hypotheses are not committed UMEM note events.",
            "Boundaries are frame-window approximations, not refined acoustic onsets/offsets.",
            "Legato splitting uses a local median pitch-step heuristic; gradual transitions and subtle note changes may remain merged.",
            "No MIDI projection or maqam interpretation is performed.",
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trajectory-json", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=None)
    parser.add_argument("--max-unvoiced-gap-ms", type=float, default=30.0)
    parser.add_argument("--minimum-voiced-frames", type=int, default=3)
    parser.add_argument("--pitch-step-threshold-cents", type=float, default=40.0)
    parser.add_argument("--pitch-context-frames", type=int, default=3)
    args = parser.parse_args()

    if (not math.isfinite(args.max_unvoiced_gap_ms) or args.max_unvoiced_gap_ms < 0.0
            or args.minimum_voiced_frames < 1 or args.pitch_context_frames < 2
            or not math.isfinite(args.pitch_step_threshold_cents)
            or args.pitch_step_threshold_cents <= 0.0):
        raise SystemExit("Invalid gap, minimum frame count, pitch-step threshold, or context size")

    try:
        trajectory = json.loads(args.trajectory_json.read_text(encoding="utf-8"))
        result = segment_trajectory(
            trajectory,
            max_unvoiced_gap_ms=args.max_unvoiced_gap_ms,
            minimum_voiced_frames=args.minimum_voiced_frames,
            pitch_step_threshold_cents=args.pitch_step_threshold_cents,
            pitch_context_frames=args.pitch_context_frames,
        )
    except (OSError, json.JSONDecodeError, KeyError, TypeError, ValueError) as error:
        raise SystemExit(f"Unable to segment pitch trajectory: {error}") from error

    serialized = json.dumps(result, indent=2, sort_keys=True) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(serialized, encoding="utf-8")
    print(serialized, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
