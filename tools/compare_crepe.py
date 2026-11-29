#!/usr/bin/env python3
"""Research-only offline CREPE-ONNX comparison on deterministic HMS synthetic fixtures."""

from __future__ import annotations

import argparse
import hashlib
import importlib.metadata
import json
import math
import os
import platform
import sys
import time
from pathlib import Path

try:
    from .evaluate_pitch_trajectory import evaluate
    from .generate_synthetic_annotations import ground_truth_pitch
except ImportError:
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
SAMPLE_RATE = 16_000


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=None)
    parser.add_argument("--minimum-voiced-probability", type=float, default=0.5)
    parser.add_argument("--frame-shift", type=float, default=0.01)
    parser.add_argument("--model-capacity", choices=("tiny", "small", "medium", "large", "full"), default="tiny")
    parser.add_argument("--require-crepe-predictor-version", default="0.2.0")
    args = parser.parse_args()

    threshold = args.minimum_voiced_probability
    if not math.isfinite(threshold) or not 0.0 <= threshold <= 1.0:
        raise SystemExit("--minimum-voiced-probability must be finite and in 0..1")
    if not math.isfinite(args.frame_shift) or args.frame_shift <= 0.0:
        raise SystemExit("--frame-shift must be finite and positive")

    try:
        import librosa
        import numpy as np
        from crepe_predictor import CrepePredictor
    except ImportError as error:
        raise SystemExit(
            "CREPE research requires optional librosa, NumPy, SciPy, ONNX Runtime, and crepe-predictor."
        ) from error

    package_version = importlib.metadata.version("crepe-predictor")
    if args.require_crepe_predictor_version and package_version != args.require_crepe_predictor_version:
        raise SystemExit(
            f"Required crepe-predictor {args.require_crepe_predictor_version}, found {package_version}"
        )

    hop_length = round(SAMPLE_RATE * args.frame_shift)
    if hop_length < 1:
        raise SystemExit("frame shift is shorter than one 16 kHz sample")

    cache_root = Path(os.environ.get("CREPE_CACHE_DIR", Path.home() / ".cache"))
    checkpoint_path = cache_root / "crepe_predictor" / "checkpoints" / f"{args.model_capacity}.onnx"
    predictor = CrepePredictor(args.model_capacity, onnx_providers=["CPUExecutionProvider"])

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

        audio, sample_rate = librosa.load(path, sr=SAMPLE_RATE, mono=True)
        if int(sample_rate) != SAMPLE_RATE:
            raise ValueError(f"Unexpected CREPE sample rate for {fixture_id}: {sample_rate}")

        started = time.perf_counter()
        prediction = predictor.predict(
            audio,
            viterbi=False,
            center=True,
            frame_shift=args.frame_shift,
        )
        elapsed_seconds = time.perf_counter() - started

        expected_frames = 1 + len(audio) // hop_length
        if len(prediction) != expected_frames:
            raise ValueError(
                f"{fixture_id}: CREPE returned {len(prediction)} frames; expected {expected_frames}"
            )

        frames = []
        ground_truth = {}
        raw_voiced_count = 0
        gated_values = []
        for index, (raw_probability, raw_f0) in enumerate(prediction):
            time_ns = index * hop_length * 1_000_000_000 // SAMPLE_RATE
            center_time_s = time_ns / 1_000_000_000
            expected_hz = ground_truth_pitch(fixture_id, center_time_s)
            ground_truth[time_ns] = {
                "voiced": expected_hz is not None,
                "f0_hz": expected_hz,
            }

            probability = float(raw_probability)
            f0_hz = float(raw_f0)
            if not math.isfinite(probability) or not 0.0 <= probability <= 1.0:
                raise ValueError(f"CREPE returned invalid voicing probability at {fixture_id} frame {index}")
            if not math.isfinite(f0_hz) or f0_hz <= 0.0:
                raise ValueError(f"CREPE returned invalid F0 at {fixture_id} frame {index}")

            voiced = probability >= threshold
            raw_voiced_count += int(probability > 0.0)
            if voiced:
                gated_values.append(f0_hz)
            frames.append({
                "time_ns": time_ns,
                "voiced": voiced,
                "f0_hz": f0_hz if voiced else None,
            })

        metrics = evaluate({"frames": frames}, ground_truth)
        records.append({
            "fixture_id": fixture_id,
            "fixture_sha256": digest,
            "sample_rate_hz": SAMPLE_RATE,
            "frame_count": len(prediction),
            "nonzero_voicing_probability_frames": raw_voiced_count,
            "gated_voiced_frames": len(gated_values),
            "voiced_probability_min": float(np.min(prediction[:, 0])),
            "voiced_probability_median": float(np.median(prediction[:, 0])),
            "median_f0_hz": float(np.median(gated_values)) if gated_values else None,
            "minimum_f0_hz": float(np.min(gated_values)) if gated_values else None,
            "maximum_f0_hz": float(np.max(gated_values)) if gated_values else None,
            "processing_seconds": elapsed_seconds,
            "metrics": metrics,
        })

    report = {
        "tool": "crepe-predictor ONNX",
        "crepe_predictor_version": package_version,
        "model_capacity": args.model_capacity,
        "model_checkpoint_source": "https://media.githubusercontent.com/media/mxmpl/crepe-predictor/main/checkpoints/" + f"{args.model_capacity}.onnx",
        "model_checkpoint_sha256": hashlib.sha256(checkpoint_path.read_bytes()).hexdigest(),
        "model_checkpoint_bytes": checkpoint_path.stat().st_size,
        "python_version": platform.python_version(),
        "numpy_version": np.__version__,
        "librosa_version": librosa.__version__,
        "configuration": {
            "sample_rate_hz": SAMPLE_RATE,
            "frame_shift_seconds": args.frame_shift,
            "center": True,
            "viterbi": False,
            "minimum_voiced_probability": threshold,
            "pitch_reference_time": "centered_frame_timestamp",
        },
        "fixture_manifest_sha256": hashlib.sha256(manifest_path.read_bytes()).hexdigest(),
        "fixtures": records,
        "limitations": [
            "Offline comparator only; no HMS runtime dependency is adopted.",
            "Synthetic fixtures do not establish human-humming transcription quality.",
            "The voicing probability threshold is an explicit experiment parameter, not a calibrated confidence threshold.",
            "Processing time is a single-run observation, not a stable performance benchmark.",
            "The tiny model capacity is used for a low-cost CPU research run; it is not a full-capacity benchmark.",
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
