#!/usr/bin/env python3
"""Run the frame-level evaluator against generated synthetic ground truth."""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path


def locate_probe(root: Path) -> Path:
    for candidate in (
        root / "build" / "hms_yin_probe",
        root / "build" / "hms_yin_probe.exe",
        root / "build" / "Release" / "hms_yin_probe.exe",
        root / "build" / "Debug" / "hms_yin_probe.exe",
    ):
        if candidate.is_file():
            return candidate
    raise FileNotFoundError("Could not locate hms_yin_probe")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-dir", type=Path, required=True)
    parser.add_argument("--annotation-dir", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[1]
    probe = locate_probe(root)
    evaluator = root / "tools" / "evaluate_pitch_trajectory.py"
    args.output_dir.mkdir(parents=True, exist_ok=True)

    thresholds = {
        "tone_220": 1.0,
        "tone_440": 1.0,
        "microtone_440_plus_50c": 1.0,
        "harmonic_220": 1.0,
        "glide_220_330": 8.0,
        "microtonal_glide_220_plus_100c": 8.0,
        "vibrato_220": 8.0,
    }
    reports = {}
    for fixture_id in (*thresholds.keys(), "silence", "seeded_noise"):
        trajectory = args.output_dir / f"{fixture_id}.trajectory.json"
        report_path = args.output_dir / f"{fixture_id}.metrics.json"
        command = [str(probe), "--input", str(args.fixture_dir / f"{fixture_id}.wav")]
        if fixture_id in ("silence", "seeded_noise"):
            command.append("--expect-unvoiced")
        command.extend(("--trajectory-json", str(trajectory)))
        subprocess.run(command, check=True, capture_output=True, text=True)

        subprocess.run(
            [
                sys.executable,
                str(evaluator),
                "--trajectory-json",
                str(trajectory),
                "--ground-truth-csv",
                str(args.annotation_dir / f"{fixture_id}.frames.csv"),
                "--output",
                str(report_path),
            ],
            check=True,
            capture_output=True,
            text=True,
        )
        report = json.loads(report_path.read_text(encoding="utf-8"))
        reports[fixture_id] = report

        if report["unmatched_prediction_frames"] or report["unmatched_ground_truth_frames"]:
            raise AssertionError(f"{fixture_id}: frame timestamps did not align")
        if fixture_id in thresholds:
            pitch = report["pitch"]
            if pitch["median_absolute_error_cents"] is None:
                raise AssertionError(f"{fixture_id}: expected pitch comparisons")
            if pitch["median_absolute_error_cents"] > thresholds[fixture_id]:
                raise AssertionError(
                    f"{fixture_id}: median error {pitch['median_absolute_error_cents']:.3f} "
                    f"cents exceeds {thresholds[fixture_id]}"
                )
            if report["voicing"]["false_positive"] or report["voicing"]["false_negative"]:
                raise AssertionError(f"{fixture_id}: unexpected voicing classification errors")
        else:
            voicing = report["voicing"]
            if voicing["false_positive"] or voicing["false_negative"] or voicing["true_negative"] != 83:
                raise AssertionError(f"{fixture_id}: silence/noise should remain unvoiced")

    print(json.dumps({
        fixture_id: {
            "matched_frames": report["matched_frames"],
            "voicing": report["voicing"],
            "pitch": report["pitch"],
        }
        for fixture_id, report in reports.items()
    }, indent=2, sort_keys=True))
    print("Synthetic frame-level pitch evaluation checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
