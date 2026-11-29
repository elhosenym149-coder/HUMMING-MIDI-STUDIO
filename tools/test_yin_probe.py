#!/usr/bin/env python3
"""Run the experimental C++ YIN probe against generated WAV fixtures."""

from __future__ import annotations

import argparse
import json
import math
import subprocess
import statistics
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
    root = Path(__file__).resolve().parents[1]
    probe = locate_probe(root)
    segmenter = root / "tools" / "segment_note_hypotheses.py"
    fixture_dir = args.fixture_dir

    checks = (
        ("tone_220.wav", ("--expected-hz", "220", "--tolerance-cents", "5")),
        ("tone_440.wav", ("--expected-hz", "440", "--tolerance-cents", "5")),
        (
            "microtone_440_plus_50c.wav",
            (
                "--expected-hz",
                str(440.0 * (2.0 ** (50.0 / 1200.0))),
                "--tolerance-cents",
                "2",
            ),
        ),
        ("harmonic_220.wav", ("--expected-hz", "220", "--tolerance-cents", "8")),
        ("silence.wav", ("--expect-unvoiced",)),
        ("seeded_noise.wav", ("--expect-unvoiced",)),
    )
    for filename, options in checks:
        report = run_probe(probe, fixture_dir / filename, *options)
        print(f"{filename}: {json.dumps(report, sort_keys=True)}")

    with tempfile.TemporaryDirectory() as temporary:
        temporary_dir = Path(temporary)

        tone_trajectory_path = temporary_dir / "tone_trajectory.json"
        run_probe(
            probe,
            fixture_dir / "tone_220.wav",
            "--trajectory-json",
            str(tone_trajectory_path),
        )
        tone_trajectory = json.loads(tone_trajectory_path.read_text(encoding="utf-8"))
        tone_frames = tone_trajectory["frames"]
        if tone_trajectory.get("fixture_id") != "tone_220":
            raise AssertionError("Trajectory must retain its fixture identity")
        if tone_trajectory.get("frame_time_reference") != "window_start":
            raise AssertionError("Trajectory frame timestamps must declare window-start anchoring")
        if tone_trajectory.get("pitch_reference_time") != "window_center":
            raise AssertionError("Trajectory pitch values must declare window-center reference")
        estimator = tone_trajectory.get("estimator", {})
        if estimator.get("name") != "HMS experimental YIN" or not estimator.get("parameters"):
            raise AssertionError("Trajectory must preserve estimator identity and parameters")
        expected_center_ns = (1024 * 1_000_000_000) // 44_100
        if tone_frames[0].get("pitch_reference_time_ns") != expected_center_ns:
            raise AssertionError("Trajectory must expose the nominal analysis-window center timestamp")
        if not tone_frames or not all(frame["voiced"] for frame in tone_frames):
            raise AssertionError("Stable tone trajectory should retain voiced frames")
        if any(frame["f0_hz"] is None or frame["pitch_cents_a4"] is None for frame in tone_frames):
            raise AssertionError("Voiced trajectory frames must preserve Hz and continuous cents")

        micro_glide_path = temporary_dir / "microtonal_glide_trajectory.json"
        run_probe(
            probe,
            fixture_dir / "microtonal_glide_220_plus_100c.wav",
            "--trajectory-json",
            str(micro_glide_path),
        )
        micro_glide_frames = [
            frame for frame in json.loads(micro_glide_path.read_text(encoding="utf-8"))["frames"]
            if frame["voiced"]
        ]
        if len(micro_glide_frames) < 10:
            raise AssertionError("Microtonal glide should retain a usable voiced trajectory")
        first_micro = statistics.median(
            frame["pitch_cents_a4"] for frame in micro_glide_frames[:5]
        )
        last_micro = statistics.median(
            frame["pitch_cents_a4"] for frame in micro_glide_frames[-5:]
        )
        if not 70.0 <= last_micro - first_micro <= 130.0:
            raise AssertionError("Microtonal glide should preserve approximately 100 cents of continuous movement")

        glide_path = temporary_dir / "glide_trajectory.json"
        run_probe(probe, fixture_dir / "glide_220_330.wav", "--trajectory-json", str(glide_path))
        glide_frames = [frame for frame in json.loads(glide_path.read_text())["frames"] if frame["voiced"]]
        if len(glide_frames) < 10:
            raise AssertionError("Glide should retain a usable voiced trajectory")
        first_glide = statistics.median(frame["f0_hz"] for frame in glide_frames[:5])
        last_glide = statistics.median(frame["f0_hz"] for frame in glide_frames[-5:])
        if last_glide <= first_glide + 40.0:
            raise AssertionError("Ascending glide was not preserved in the pitch trajectory")

        vibrato_path = temporary_dir / "vibrato_trajectory.json"
        run_probe(probe, fixture_dir / "vibrato_220.wav", "--trajectory-json", str(vibrato_path))
        vibrato_frames = [frame for frame in json.loads(vibrato_path.read_text())["frames"] if frame["voiced"]]
        if len(vibrato_frames) < 10:
            raise AssertionError("Vibrato should retain a usable voiced trajectory")
        vibrato_values = [frame["f0_hz"] for frame in vibrato_frames]
        if min(vibrato_values) < 190.0 or max(vibrato_values) > 250.0:
            raise AssertionError("Vibrato trajectory is outside the expected pitch region")
        if any(
            right["time_ns"] <= left["time_ns"]
            for left, right in zip(tone_frames, tone_frames[1:])
        ):
            raise AssertionError("Trajectory timestamps must be strictly increasing")
        if any(
            right["pitch_reference_time_ns"] <= left["pitch_reference_time_ns"]
            for left, right in zip(tone_frames, tone_frames[1:])
        ):
            raise AssertionError("Pitch reference timestamps must be strictly increasing")

        def segment(trajectory_path: Path, output_path: Path) -> dict[str, object]:
            subprocess.run(
                [
                    sys.executable,
                    str(segmenter),
                    "--trajectory-json",
                    str(trajectory_path),
                    "--output",
                    str(output_path),
                ],
                check=True,
                capture_output=True,
                text=True,
            )
            return json.loads(output_path.read_text(encoding="utf-8"))

        phrase_trajectory_path = temporary_dir / "two_note_trajectory.json"
        run_probe(
            probe,
            fixture_dir / "two_note_phrase.wav",
            "--trajectory-json",
            str(phrase_trajectory_path),
        )
        phrase_hypotheses = segment(
            phrase_trajectory_path,
            temporary_dir / "two_note_hypotheses.json",
        )["hypotheses"]
        if len(phrase_hypotheses) != 2:
            raise AssertionError(f"Expected two separated note hypotheses, got {len(phrase_hypotheses)}")
        phrase_pitches = sorted(item["median_f0_hz"] for item in phrase_hypotheses)
        if abs(1200.0 * math.log2(phrase_pitches[0] / 220.0)) > 15.0:
            raise AssertionError("First note hypothesis is not near 220 Hz")
        if abs(1200.0 * math.log2(phrase_pitches[1] / 330.0)) > 15.0:
            raise AssertionError("Second note hypothesis is not near 330 Hz")

        legato_trajectory_path = temporary_dir / "legato_two_note_trajectory.json"
        run_probe(
            probe,
            fixture_dir / "legato_two_note_phrase.wav",
            "--trajectory-json",
            str(legato_trajectory_path),
        )
        legato_hypotheses = segment(
            legato_trajectory_path,
            temporary_dir / "legato_two_note_hypotheses.json",
        )["hypotheses"]
        if len(legato_hypotheses) != 2:
            raise AssertionError(
                "A sustained legato pitch step without silence should split into two hypotheses; "
                f"got {len(legato_hypotheses)}: "
                f"{[(round(item['median_f0_hz'], 2), item['voiced_frame_count'], item['start_ns'], item['end_ns']) for item in legato_hypotheses]}"
            )
        legato_pitches = sorted(item["median_f0_hz"] for item in legato_hypotheses)
        if abs(1200.0 * math.log2(legato_pitches[0] / 220.0)) > 25.0:
            raise AssertionError("First legato note hypothesis is not near 220 Hz")
        if abs(1200.0 * math.log2(legato_pitches[1] / 330.0)) > 25.0:
            raise AssertionError("Second legato note hypothesis is not near 330 Hz")

        glide_hypotheses = segment(
            glide_path,
            temporary_dir / "glide_hypotheses.json",
        )["hypotheses"]
        if len(glide_hypotheses) != 1:
            raise AssertionError("A continuous glide should remain one note hypothesis")
        glide_curve = glide_hypotheses[0]["pitch_curve"]
        if glide_curve[-1]["frequency_hz"] <= glide_curve[0]["frequency_hz"]:
            raise AssertionError("Glide note hypothesis must preserve ascending pitch curve")

        vibrato_hypotheses = segment(
            vibrato_path,
            temporary_dir / "vibrato_hypotheses.json",
        )["hypotheses"]
        if len(vibrato_hypotheses) != 1:
            raise AssertionError("Vibrato should remain one note hypothesis")
        silence_trajectory_path = temporary_dir / "silence_trajectory.json"
        run_probe(
            probe,
            fixture_dir / "silence.wav",
            "--expect-unvoiced",
            "--trajectory-json",
            str(silence_trajectory_path),
        )
        silence_hypotheses = segment(
            silence_trajectory_path,
            temporary_dir / "silence_hypotheses.json",
        )["hypotheses"]
        if silence_hypotheses:
            raise AssertionError("Silence must not produce note hypotheses")

        stereo_path = temporary_dir / "unsupported_stereo.wav"
        with wave.open(str(stereo_path), "wb") as wav:
            wav.setnchannels(2)
            wav.setsampwidth(2)
            wav.setframerate(44_100)
            wav.writeframes(b"\x00\x00\x00\x00" * 2048)

        pcm8_path = temporary_dir / "unsupported_pcm8.wav"
        with wave.open(str(pcm8_path), "wb") as wav:
            wav.setnchannels(1)
            wav.setsampwidth(1)
            wav.setframerate(44_100)
            wav.writeframes(b"\x80" * 2048)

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
