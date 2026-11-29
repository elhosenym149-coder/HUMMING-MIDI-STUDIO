#!/usr/bin/env python3
"""Generate frame-aligned synthetic pitch ground truth for HMS fixtures."""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
from pathlib import Path


def ground_truth_pitch(fixture_id: str, center_time_s: float) -> float | None:
    if fixture_id == "tone_220" or fixture_id == "harmonic_220":
        return 220.0
    if fixture_id == "tone_440":
        return 440.0
    if fixture_id == "microtone_440_plus_50c":
        return 440.0 * (2.0 ** (50.0 / 1200.0))
    if fixture_id == "glide_220_330":
        return 220.0 + 110.0 * center_time_s
    if fixture_id == "microtonal_glide_220_plus_100c":
        return 220.0 * (2.0 ** (100.0 * center_time_s / 1200.0))
    if fixture_id == "vibrato_220":
        return 220.0 + 5.0 * math.sin(2.0 * math.pi * 5.0 * center_time_s)
    if fixture_id == "two_note_phrase":
        if 0.0 <= center_time_s < 0.35:
            return 220.0
        if 0.55 <= center_time_s < 0.90:
            return 330.0
        return None
    if fixture_id == "legato_two_note_phrase":
        return 220.0 if center_time_s < 0.5 else 330.0
    if fixture_id in ("silence", "seeded_noise"):
        return None
    raise ValueError(f"Unknown synthetic fixture: {fixture_id}")


def write_annotations(fixture: dict, output_dir: Path, frame_size: int, hop_size: int) -> Path:
    fixture_id = fixture["fixture_id"]
    sample_rate = int(fixture["sample_rate_hz"])
    sample_count = int(fixture["sample_count"])
    if sample_rate <= 0 or sample_count < frame_size:
        raise ValueError(f"Fixture {fixture_id} is too short or has an invalid sample rate")
    output_dir.mkdir(parents=True, exist_ok=True)
    path = output_dir / f"{fixture_id}.frames.csv"

    with path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(("time_ns", "voiced", "f0_hz"))
        for start_sample in range(0, sample_count - frame_size + 1, hop_size):
            time_ns = start_sample * 1_000_000_000 // sample_rate
            center_time_s = (start_sample + frame_size / 2.0) / sample_rate
            frequency = ground_truth_pitch(fixture_id, center_time_s)
            writer.writerow((
                time_ns,
                "true" if frequency is not None else "false",
                f"{frequency:.9f}" if frequency is not None else "",
            ))
    metadata = {
        "annotation_version": "0.1.0",
        "fixture_id": fixture_id,
        "fixture_sha256": fixture["sha256"],
        "annotation_file": path.name,
        "annotation_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "sample_rate_hz": sample_rate,
        "sample_count": sample_count,
        "frame_size_samples": frame_size,
        "hop_size_samples": hop_size,
        "timestamp_reference": "analysis_window_start",
        "pitch_reference": "analysis_window_center",
        "timebase": "integer_nanoseconds_from_source_start",
        "purpose": "synthetic_frame_aligned_ground_truth_only",
    }
    metadata_path = output_dir / f"{fixture_id}.frames.metadata.json"
    metadata_path.write_text(json.dumps(metadata, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-dir", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--frame-size", type=int, default=2048)
    parser.add_argument("--hop-size", type=int, default=512)
    args = parser.parse_args()

    if args.frame_size < 2 or args.hop_size < 1:
        raise SystemExit("Frame size must be >= 2 and hop size must be >= 1")
    manifest = json.loads((args.fixture_dir / "manifest.json").read_text(encoding="utf-8"))
    paths = [
        write_annotations(fixture, args.output_dir, args.frame_size, args.hop_size)
        for fixture in manifest["fixtures"]
    ]
    print(f"Generated {len(paths)} frame-aligned annotation files in {args.output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
