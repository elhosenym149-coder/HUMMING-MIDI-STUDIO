#!/usr/bin/env python3
"""Convert fused HMS pitch consensus into evidence-preserving note hypotheses.

This is an offline adapter: it does not run pitch models, quantize pitch, or
commit UMEM events. Source timing and sample geometry must be supplied by the
audio importer so sample positions are never guessed from a frame index.
"""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from typing import Any

from tools.segment_note_hypotheses import segment_trajectory

INPUT_SCHEMA = "hms.pitch_consensus.v1"


def consensus_to_hypotheses(
    consensus: dict[str, Any],
    sample_rate_hz: int,
    sample_count: int,
    frame_size_samples: int,
    max_unvoiced_gap_ms: float = 30.0,
    minimum_voiced_frames: int = 3,
) -> dict[str, Any]:
    if consensus.get("schema_version") != INPUT_SCHEMA:
        raise ValueError(f"Expected schema_version {INPUT_SCHEMA}")
    for name, value in (("sample_rate_hz", sample_rate_hz),
                        ("sample_count", sample_count),
                        ("frame_size_samples", frame_size_samples)):
        if isinstance(value, bool) or not isinstance(value, int) or value <= 0:
            raise ValueError(f"{name} must be a positive integer")
    if not math.isfinite(max_unvoiced_gap_ms) or max_unvoiced_gap_ms < 0:
        raise ValueError("max_unvoiced_gap_ms must be finite and non-negative")
    if isinstance(minimum_voiced_frames, bool) or not isinstance(minimum_voiced_frames, int) or minimum_voiced_frames < 1:
        raise ValueError("minimum_voiced_frames must be a positive integer")

    frames = consensus.get("frames")
    if not isinstance(frames, list):
        raise ValueError("consensus frames must be an array")
    duration_ns = sample_count * 1_000_000_000 // sample_rate_hz
    trajectory_frames = []
    evidence_by_time: dict[int, dict[str, Any]] = {}
    previous_time = -1

    for frame in frames:
        if not isinstance(frame, dict):
            raise ValueError("each consensus frame must be an object")
        time_ns = frame.get("time_ns")
        if isinstance(time_ns, bool) or not isinstance(time_ns, int) or time_ns < 0 or time_ns <= previous_time:
            raise ValueError("consensus time_ns values must be strictly increasing non-negative integers")
        if time_ns * sample_rate_hz >= sample_count * 1_000_000_000:
            raise ValueError("consensus frame timestamp must fall before source end")
        previous_time = time_ns
        voiced = frame.get("voiced")
        if not isinstance(voiced, bool):
            raise ValueError("consensus voiced must be boolean")
        hz = frame.get("f0_hz")
        confidence = frame.get("confidence")
        if isinstance(confidence, bool) or not isinstance(confidence, (int, float)) or not math.isfinite(float(confidence)) or not 0 <= confidence <= 1:
            raise ValueError("consensus confidence must be finite and in [0, 1]")
        if voiced:
            if isinstance(hz, bool) or not isinstance(hz, (int, float)) or not math.isfinite(float(hz)) or hz <= 0:
                raise ValueError("voiced consensus frames require positive finite f0_hz")
        elif hz is not None:
            raise ValueError("unvoiced consensus frames must have f0_hz=null")

        start_sample = int(round(time_ns * sample_rate_hz / 1_000_000_000))
        # Rounding may reach the final boundary for a timestamp in the last
        # fractional sample; keep the frame anchored to the final valid sample.
        normalized = {
            "time_ns": time_ns,
            "start_sample": min(start_sample, sample_count - 1),
            "voiced": voiced,
            "f0_hz": float(hz) if voiced else None,
            "confidence": float(confidence),
        }
        trajectory_frames.append(normalized)
        evidence_by_time[time_ns] = {
            "model_count": frame.get("model_count"),
            "pitch_spread_cents": frame.get("pitch_spread_cents"),
            "observations": frame.get("observations", []),
        }

    trajectory = {
        "source": {"sample_rate_hz": sample_rate_hz, "sample_count": sample_count},
        "frame_size_samples": frame_size_samples,
        "frames": trajectory_frames,
    }
    result = segment_trajectory(
        trajectory,
        max_unvoiced_gap_ms=max_unvoiced_gap_ms,
        minimum_voiced_frames=minimum_voiced_frames,
    )
    result["method"]["id"] = "consensus-voiced-run-gap-segmenter"
    result["method"]["version"] = "0.1.0"
    result["provenance"] = {
        "input_schema": INPUT_SCHEMA,
        "consensus_method": consensus.get("method"),
        "reference_model_id": consensus.get("reference_model_id"),
        "pitch_quantization_applied": False,
        "raw_estimator_observations_preserved": True,
    }
    for hypothesis in result["hypotheses"]:
        for point in hypothesis["pitch_curve"]:
            point.update(evidence_by_time.get(point["time_ns"], {}))
    result["limitations"] = [
        "Output remains uncommitted experimental note hypotheses, not UMEM events.",
        "Frame-window boundaries approximate acoustic onsets and offsets.",
        "Legato note changes without an unvoiced gap are not split by this baseline.",
        "No maqam interpretation or MIDI projection is performed.",
        "Source sample rate, sample count, and frame size must come from the audio importer.",
    ]
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--consensus-json", type=Path, required=True)
    parser.add_argument("--sample-rate-hz", type=int, required=True)
    parser.add_argument("--sample-count", type=int, required=True)
    parser.add_argument("--frame-size-samples", type=int, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--max-unvoiced-gap-ms", type=float, default=30.0)
    parser.add_argument("--minimum-voiced-frames", type=int, default=3)
    args = parser.parse_args()
    try:
        consensus = json.loads(args.consensus_json.read_text(encoding="utf-8"))
        result = consensus_to_hypotheses(
            consensus, args.sample_rate_hz, args.sample_count,
            args.frame_size_samples, args.max_unvoiced_gap_ms,
            args.minimum_voiced_frames,
        )
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    except (OSError, json.JSONDecodeError, TypeError, ValueError, KeyError) as error:
        raise SystemExit(f"Consensus-to-hypotheses conversion failed: {error}") from error
    print(json.dumps({"hypotheses": len(result["hypotheses"]),
                      "schema_version": result["schema_version"]}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
