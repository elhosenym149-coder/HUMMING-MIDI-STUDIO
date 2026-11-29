#!/usr/bin/env python3
"""Optional offline pYIN comparison on the HMS deterministic synthetic fixtures."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import platform
import sys
import time
from pathlib import Path

try:
    from .evaluate_pitch_trajectory import evaluate
    from .generate_synthetic_annotations import ground_truth_pitch
except ImportError:  # Direct script execution adds tools/ to sys.path.
    from evaluate_pitch_trajectory import evaluate
    from generate_synthetic_annotations import ground_truth_pitch


FIXTURES = (
    "tone_220",
    "tone_440",
    "microtone_440_plus_50c",
    "harmonic_220",
    "glide_220_330",
    "microtonal_glide_220_plus_100c",
    "vibrato_220",
    "silence",
    "seeded_noise",
)


def validate_arguments(args: argparse.Namespace) -> None:
    if not math.isfinite(args.minimum_voiced_probability) or not 0.0 <= args.minimum_voiced_probability <= 1.0:
        raise SystemExit("--minimum-voiced-probability must be finite and in 0..1")
    if args.frame_length < 2 or args.hop_length < 1:
        raise SystemExit("--frame-length must be >= 2 and --hop-length must be >= 1")
    if not math.isfinite(args.minimum_frequency) or args.minimum_frequency <= 0.0:
        raise SystemExit("--minimum-frequency must be finite and positive")
    if not math.isfinite(args.maximum_frequency) or args.maximum_frequency <= args.minimum_frequency:
        raise SystemExit("--maximum-frequency must be finite and greater than minimum-frequency")
    if not math.isfinite(args.resolution) or args.resolution <= 0.0:
        raise SystemExit("--resolution must be finite and positive")


def build_aligned_metrics(
    f0_values,
    voiced_probabilities,
    sample_rate: int,
    frame_length: int,
    hop_length: int,
    fixture_id: str,
    minimum_voiced_probability: float,
) -> dict:
    if len(f0_values) != len(voiced_probabilities):
        raise ValueError("pYIN F0 and voiced-probability arrays have different lengths")
    if isinstance(sample_rate, bool) or not isinstance(sample_rate, int) or sample_rate <= 0:
        raise ValueError("sample_rate must be a positive integer")
    if isinstance(frame_length, bool) or not isinstance(frame_length, int) or frame_length < 2:
        raise ValueError("frame_length must be an integer >= 2")
    if isinstance(hop_length, bool) or not isinstance(hop_length, int) or hop_length < 1:
        raise ValueError("hop_length must be a positive integer")
    try:
        threshold_is_finite = math.isfinite(minimum_voiced_probability)
    except (OverflowError, TypeError, ValueError):
        threshold_is_finite = False
    if (
        isinstance(minimum_voiced_probability, bool)
        or not isinstance(minimum_voiced_probability, (int, float))
        or not threshold_is_finite
        or not 0.0 <= minimum_voiced_probability <= 1.0
    ):
        raise ValueError("minimum_voiced_probability must be finite and in 0..1")

    frames = []
    ground_truth = {}
    for index, (raw_f0, raw_probability) in enumerate(zip(f0_values, voiced_probabilities)):
        start_sample = index * hop_length
        time_ns = start_sample * 1_000_000_000 // sample_rate
        center_time_s = (start_sample + frame_length / 2.0) / sample_rate
        expected_hz = ground_truth_pitch(fixture_id, center_time_s)
        ground_truth[time_ns] = {
            "voiced": expected_hz is not None,
            "f0_hz": expected_hz,
        }

        try:
            f0_hz = float(raw_f0)
            probability = float(raw_probability)
        except (OverflowError, TypeError, ValueError) as error:
            raise ValueError(f"pYIN returned a non-numeric value at frame {index}") from error
        if math.isinf(f0_hz) or (math.isfinite(f0_hz) and f0_hz <= 0.0):
            raise ValueError(f"pYIN returned an invalid F0 value at frame {index}")
        if math.isinf(probability) or (math.isfinite(probability) and not 0.0 <= probability <= 1.0):
            raise ValueError(f"pYIN returned an invalid voiced probability at frame {index}")
        voiced = math.isfinite(f0_hz) and math.isfinite(probability) and probability >= minimum_voiced_probability
        frames.append({
            "time_ns": time_ns,
            "voiced": voiced,
            "f0_hz": f0_hz if voiced else None,
        })

    return evaluate({"frames": frames}, ground_truth)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=None)
    parser.add_argument("--minimum-voiced-probability", type=float, default=0.5)
    parser.add_argument("--frame-length", type=int, default=2048)
    parser.add_argument("--hop-length", type=int, default=512)
    parser.add_argument("--minimum-frequency", type=float, default=80.0)
    parser.add_argument("--maximum-frequency", type=float, default=800.0)
    parser.add_argument("--resolution", type=float, default=0.05)
    parser.add_argument("--require-librosa-version", default=None)
    args = parser.parse_args()
    validate_arguments(args)

    try:
        import librosa
        import numpy as np
    except ImportError as error:
        raise SystemExit(
            "pYIN comparison requires optional librosa and NumPy; "
            "install them in a separate research environment."
        ) from error

    if args.require_librosa_version and librosa.__version__ != args.require_librosa_version:
        raise SystemExit(
            f"Required librosa {args.require_librosa_version}, found {librosa.__version__}"
        )

    manifest_path = args.fixture_dir / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    manifest_fixtures = {item["fixture_id"]: item for item in manifest["fixtures"]}
    records = []

    for fixture_id in FIXTURES:
        if fixture_id not in manifest_fixtures:
            raise ValueError(f"Fixture {fixture_id} is missing from the fixture manifest")
        fixture = manifest_fixtures[fixture_id]
        path = args.fixture_dir / fixture["file"]
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        if digest != fixture["sha256"]:
            raise ValueError(f"Fixture SHA-256 mismatch: {fixture_id}")

        audio, sample_rate = librosa.load(path, sr=None, mono=True)
        if int(sample_rate) != int(fixture["sample_rate_hz"]):
            raise ValueError(f"Unexpected sample rate for {fixture_id}: {sample_rate}")
        expected_frames = 1 + (len(audio) - args.frame_length) // args.hop_length
        if expected_frames < 1:
            raise ValueError(f"Fixture {fixture_id} is shorter than the configured frame length")

        started = time.perf_counter()
        f0, voiced_flag, voiced_probability = librosa.pyin(
            audio,
            fmin=args.minimum_frequency,
            fmax=args.maximum_frequency,
            sr=sample_rate,
            frame_length=args.frame_length,
            hop_length=args.hop_length,
            resolution=args.resolution,
            fill_na=np.nan,
            center=False,
        )
        elapsed_seconds = time.perf_counter() - started

        if len(f0) != expected_frames:
            raise ValueError(
                f"{fixture_id}: pYIN returned {len(f0)} frames; expected {expected_frames}"
            )

        raw_mask = np.isfinite(f0)
        probability_mask = np.isfinite(voiced_probability)
        gated_mask = raw_mask & probability_mask & (voiced_probability >= args.minimum_voiced_probability)
        gated_values = f0[gated_mask]
        metrics = build_aligned_metrics(
            f0,
            voiced_probability,
            int(sample_rate),
            args.frame_length,
            args.hop_length,
            fixture_id,
            args.minimum_voiced_probability,
        )

        record = {
            "fixture_id": fixture_id,
            "fixture_sha256": digest,
            "sample_rate_hz": int(sample_rate),
            "frame_count": int(len(f0)),
            "raw_finite_f0_frames": int(raw_mask.sum()),
            "pyin_voiced_flag_frames": int(np.asarray(voiced_flag, dtype=bool).sum()),
            "gated_voiced_frames": int(gated_mask.sum()),
            "voiced_probability_min": float(np.nanmin(voiced_probability)) if len(voiced_probability) and np.isfinite(voiced_probability).any() else None,
            "voiced_probability_median": float(np.nanmedian(voiced_probability)) if len(voiced_probability) and np.isfinite(voiced_probability).any() else None,
            "median_f0_hz": float(np.median(gated_values)) if len(gated_values) else None,
            "minimum_f0_hz": float(np.min(gated_values)) if len(gated_values) else None,
            "maximum_f0_hz": float(np.max(gated_values)) if len(gated_values) else None,
            "processing_seconds": elapsed_seconds,
            "metrics": metrics,
        }
        records.append(record)

    report = {
        "tool": "librosa.pyin",
        "librosa_version": librosa.__version__,
        "numpy_version": np.__version__,
        "python_version": platform.python_version(),
        "configuration": {
            "frame_length": args.frame_length,
            "hop_length": args.hop_length,
            "minimum_frequency_hz": args.minimum_frequency,
            "maximum_frequency_hz": args.maximum_frequency,
            "resolution_semitones": args.resolution,
            "center": False,
            "frame_time_reference": "analysis_window_start",
            "pitch_reference_time": "analysis_window_center",
            "minimum_voiced_probability": args.minimum_voiced_probability,
        },
        "fixture_manifest_version": manifest.get("manifest_version"),
        "fixture_manifest_sha256": hashlib.sha256(manifest_path.read_bytes()).hexdigest(),
        "fixtures": records,
        "limitations": [
            "Offline comparator only; not an HMS runtime dependency.",
            "Synthetic fixtures do not establish human-humming transcription quality.",
            "The voiced-probability threshold is an explicit experiment parameter, not a calibrated confidence threshold.",
            "Processing time is a single-run observation, not a stable performance benchmark.",
        ],
    }
    serialized = json.dumps(report, indent=2, sort_keys=True) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(serialized, encoding="utf-8")
    print(serialized, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
