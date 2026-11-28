#!/usr/bin/env python3
"""Optional offline pYIN comparison against the HMS synthetic WAV fixtures."""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path


EXPECTED_HZ = {
    "tone_220": 220.0,
    "tone_440": 440.0,
    "harmonic_220": 220.0,
}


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
    args = parser.parse_args()

    try:
        import librosa
        import numpy as np
    except ImportError as error:
        raise SystemExit(
            "pYIN comparison requires optional librosa and NumPy; "
            "install them in a separate research environment."
        ) from error

    if not 0.0 <= args.minimum_voiced_probability <= 1.0:
        raise SystemExit("--minimum-voiced-probability must be in 0..1")

    fixtures = (
        "tone_220",
        "tone_440",
        "harmonic_220",
        "glide_220_330",
        "vibrato_220",
        "silence",
        "seeded_noise",
    )
    records = []
    for fixture_id in fixtures:
        path = args.fixture_dir / f"{fixture_id}.wav"
        audio, sample_rate = librosa.load(path, sr=None, mono=True)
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

        raw_mask = np.isfinite(f0)
        gated_mask = raw_mask & (voiced_probability >= args.minimum_voiced_probability)
        raw_values = f0[raw_mask]
        gated_values = f0[gated_mask]
        record = {
            "fixture_id": fixture_id,
            "sample_rate_hz": int(sample_rate),
            "frame_count": int(len(f0)),
            "raw_voiced_frames": int(raw_mask.sum()),
            "gated_voiced_frames": int(gated_mask.sum()),
            "voiced_probability_min": float(np.min(voiced_probability)) if len(voiced_probability) else None,
            "voiced_probability_median": float(np.median(voiced_probability)) if len(voiced_probability) else None,
            "median_f0_hz": float(np.median(gated_values)) if len(gated_values) else None,
            "minimum_f0_hz": float(np.min(gated_values)) if len(gated_values) else None,
            "maximum_f0_hz": float(np.max(gated_values)) if len(gated_values) else None,
            "expected_f0_hz": EXPECTED_HZ.get(fixture_id),
        }
        expected = EXPECTED_HZ.get(fixture_id)
        if expected is not None and record["median_f0_hz"] is not None:
            record["median_error_cents"] = 1200.0 * math.log2(record["median_f0_hz"] / expected)
        records.append(record)

    report = {
        "tool": "librosa.pyin",
        "librosa_version": librosa.__version__,
        "configuration": {
            "frame_length": args.frame_length,
            "hop_length": args.hop_length,
            "minimum_frequency_hz": args.minimum_frequency,
            "maximum_frequency_hz": args.maximum_frequency,
            "resolution_semitones": args.resolution,
            "center": False,
            "minimum_voiced_probability": args.minimum_voiced_probability,
        },
        "fixtures": records,
        "limitations": [
            "Offline comparator only; not an HMS runtime dependency.",
            "Synthetic fixtures do not establish human-humming transcription quality.",
            "Voicing threshold must be justified and evaluated on annotated data.",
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
