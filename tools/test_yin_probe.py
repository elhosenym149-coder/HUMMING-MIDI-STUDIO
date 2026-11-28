#!/usr/bin/env python3
"""Run the experimental C++ YIN probe against generated WAV fixtures."""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path


def locate_probe(root: Path) -> Path:
    candidates = (
        root / "build" / "hms_yin_probe",
        root / "build" / "hms_yin_probe.exe",
        root / "build" / "Release" / "hms_yin_probe.exe",
        root / "build" / "Debug" / "hms_yin_probe.exe",
    )
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise FileNotFoundError("Could not locate hms_yin_probe in the CMake build directory")


def run_probe(probe: Path, fixture: Path, *options: str) -> dict[str, object]:
    result = subprocess.run(
        [str(probe), "--input", str(fixture), *options],
        check=True,
        capture_output=True,
        text=True,
    )
    return json.loads(result.stdout)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-dir", type=Path, required=True)
    args = parser.parse_args()
    probe = locate_probe(Path(__file__).resolve().parents[1])
    fixture_dir = args.fixture_dir

    checks = (
        ("tone_220.wav", ("--expected-hz", "220", "--tolerance-cents", "5")),
        ("tone_440.wav", ("--expected-hz", "440", "--tolerance-cents", "5")),
        ("harmonic_220.wav", ("--expected-hz", "220", "--tolerance-cents", "8")),
        ("silence.wav", ("--expect-unvoiced",)),
    )
    for filename, options in checks:
        report = run_probe(probe, fixture_dir / filename, *options)
        print(f"{filename}: {json.dumps(report, sort_keys=True)}")
    print("End-to-end WAV-to-pitch fixture checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
