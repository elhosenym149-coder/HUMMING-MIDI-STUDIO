#!/usr/bin/env python3
"""Generate deterministic mono PCM16 WAV fixtures for HMS evaluation scaffolding."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import random
import wave
from pathlib import Path

SAMPLE_RATE = 44_100
DURATION_SECONDS = 1.0
AMPLITUDE = 0.65
SEED = 20261128


def samples_for(name: str, count: int) -> list[float]:
    rng = random.Random(SEED)
    values: list[float] = []

    for index in range(count):
        t = index / SAMPLE_RATE
        if name == "silence":
            value = 0.0
        elif name == "tone_220":
            value = math.sin(2.0 * math.pi * 220.0 * t)
        elif name == "tone_440":
            value = math.sin(2.0 * math.pi * 440.0 * t)
        elif name == "microtone_440_plus_50c":
            frequency = 440.0 * (2.0 ** (50.0 / 1200.0))
            value = math.sin(2.0 * math.pi * frequency * t)
        elif name == "harmonic_220":
            value = (
                0.70 * math.sin(2.0 * math.pi * 220.0 * t)
                + 0.22 * math.sin(2.0 * math.pi * 440.0 * t)
                + 0.08 * math.sin(2.0 * math.pi * 660.0 * t)
            )
        elif name == "glide_220_330":
            duration = DURATION_SECONDS
            phase = 2.0 * math.pi * (220.0 * t + 0.5 * 110.0 * t * t / duration)
            value = math.sin(phase)
        elif name == "microtonal_glide_220_plus_100c":
            cents_per_second = 100.0 / DURATION_SECONDS
            exponent = math.log(2.0) * cents_per_second / 1200.0
            phase_cycles = 220.0 * math.expm1(exponent * t) / exponent
            value = math.sin(2.0 * math.pi * phase_cycles)
        elif name == "vibrato_220":
            phase_cycles = 220.0 * t + 5.0 * (1.0 - math.cos(2.0 * math.pi * 5.0 * t)) / (2.0 * math.pi * 5.0)
            value = math.sin(2.0 * math.pi * phase_cycles)
        elif name == "two_note_phrase":
            if 0.0 <= t < 0.35:
                value = math.sin(2.0 * math.pi * 220.0 * t)
            elif 0.55 <= t < 0.90:
                value = math.sin(2.0 * math.pi * 330.0 * t)
            else:
                value = 0.0
        elif name == "legato_two_note_phrase":
            phase_cycles = 220.0 * min(t, 0.5) + 330.0 * max(0.0, t - 0.5)
            value = math.sin(2.0 * math.pi * phase_cycles)
        elif name == "seeded_noise":
            value = rng.uniform(-1.0, 1.0) * 0.02
        else:
            raise ValueError(f"Unknown fixture: {name}")
        values.append(value)

    peak = max((abs(value) for value in values), default=0.0)
    scale = AMPLITUDE / peak if peak > 0.0 and name != "seeded_noise" else 1.0
    return [max(-1.0, min(1.0, value * scale)) for value in values]


def write_fixture(output_dir: Path, name: str) -> dict[str, object]:
    frame_count = int(SAMPLE_RATE * DURATION_SECONDS)
    samples = samples_for(name, frame_count)
    pcm = bytearray()
    for value in samples:
        quantized = int(round(value * 32767.0))
        pcm.extend(int(quantized).to_bytes(2, byteorder="little", signed=True))

    path = output_dir / f"{name}.wav"
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SAMPLE_RATE)
        wav.writeframes(bytes(pcm))

    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    return {
        "fixture_id": name,
        "file": path.name,
        "sha256": digest,
        "sample_rate_hz": SAMPLE_RATE,
        "channels": 1,
        "encoding": "PCM_S16LE",
        "duration_seconds": DURATION_SECONDS,
        "sample_count": frame_count,
        "provenance": "synthetic_deterministic",
        "seed": SEED if name == "seeded_noise" else None,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, required=True)
    args = parser.parse_args()
    args.output_dir.mkdir(parents=True, exist_ok=True)

    names = (
        "silence",
        "tone_220",
        "tone_440",
        "microtone_440_plus_50c",
        "harmonic_220",
        "glide_220_330",
        "microtonal_glide_220_plus_100c",
        "vibrato_220",
        "two_note_phrase",
        "legato_two_note_phrase",
        "seeded_noise",
    )
    records = [write_fixture(args.output_dir, name) for name in names]
    manifest = {
        "manifest_version": "1.0",
        "generator": "HMS synthetic fixture generator",
        "generator_version": "0.1.0",
        "sample_rate_hz": SAMPLE_RATE,
        "fixtures": records,
    }
    (args.output_dir / "manifest.json").write_text(
        json.dumps(manifest, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )
    print(f"Generated {len(records)} deterministic fixtures in {args.output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
