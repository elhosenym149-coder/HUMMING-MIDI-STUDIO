#!/usr/bin/env python3
"""Run the experimental C++ YIN probe against generated WAV fixtures."""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
import tempfile
import wave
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

    with tempfile.TemporaryDirectory() as temporary:
        temporary_dir = Path(temporary)
        stereo_path = temporary_dir / "unsupported_stereo.wav"
        with wave.open(str(stereo_path), "wb") as wav:
            wav.setnchannels(2)
            wav.setsampwidth(2)
            wav.setframerate(44_100)
            wav.writeframes(b"\\x00\\x00\\x00\\x00" * 2048)

        pcm8_path = temporary_dir / "unsupported_pcm8.wav"
        with wave.open(str(pcm8_path), "wb") as wav:
            wav.setnchannels(1)
            wav.setsampwidth(1)
            wav.setframerate(44_100)
            wav.writeframes(b"\\x80" * 2048)

        malformed_path = temporary_dir / "malformed.wav"
        malformed_path.write_bytes(b"not a RIFF/WAVE file")

        for unsupported in (stereo_path, pcm8_path, malformed_path):
            result = subprocess.run(
                [str(probe), "--input", str(unsupported)],
                capture_output=True,
                text=True,
            )
            if result.returncode == 0:
                raise AssertionError(f"Unsupported input was accepted: {unsupported.name}")
            print(f"{unsupported.name}: rejected as expected")

    print("End-to-end WAV-to-pitch and invalid-input checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
