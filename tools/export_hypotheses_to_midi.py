#!/usr/bin/env python3
"""Export experimental note hypotheses to a lossy single-track MIDI 1.0 file."""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from typing import Any


def encode_vlq(value: int) -> bytes:
    if value < 0:
        raise ValueError("MIDI delta time cannot be negative")
    buffer = value & 0x7F
    value >>= 7
    encoded = bytearray()
    while value:
        buffer <<= 8
        buffer |= ((value & 0x7F) | 0x80)
        value >>= 7
    while True:
        encoded.append(buffer & 0xFF)
        if buffer & 0x80:
            buffer >>= 8
        else:
            break
    return bytes(encoded)


def cents_to_midi_key(cents_a4: float) -> int:
    if not math.isfinite(cents_a4):
        raise ValueError("Pitch cents must be finite")
    key = int(math.floor(69.0 + cents_a4 / 100.0 + 0.5))
    if not 0 <= key <= 127:
        raise ValueError(f"Pitch maps outside MIDI key range: {key}")
    return key


def build_midi(hypotheses: list[dict[str, Any]], tempo_bpm: float = 120.0, ppq: int = 480) -> tuple[bytes, dict[str, Any]]:
    if not math.isfinite(tempo_bpm) or tempo_bpm <= 0:
        raise ValueError("Tempo must be finite and positive")
    if not 1 <= ppq <= 32767:
        raise ValueError("PPQ must be between 1 and 32767")

    microseconds_per_quarter = int(round(60_000_000.0 / tempo_bpm))
    if not 1 <= microseconds_per_quarter <= 0xFFFFFF:
        raise ValueError("Tempo cannot be represented in the MIDI tempo meta event")

    ticks_per_second = ppq * tempo_bpm / 60.0
    events: list[tuple[int, int, bytes]] = []
    tempo_event = bytes((0xFF, 0x51, 0x03)) + microseconds_per_quarter.to_bytes(3, "big")
    events.append((0, -1, tempo_event))

    projections = []
    for hypothesis in hypotheses:
        start_ns = int(hypothesis["start_ns"])
        end_ns = int(hypothesis["end_ns"])
        if start_ns < 0 or end_ns <= start_ns:
            raise ValueError(f"Invalid note hypothesis time range: {hypothesis.get('id')}")

        source_cents = float(hypothesis["median_pitch_cents_a4"])
        key = cents_to_midi_key(source_cents)
        projected_cents = (key - 69) * 100.0
        error_cents = projected_cents - source_cents
        start_tick = int(round(start_ns * ticks_per_second / 1_000_000_000.0))
        end_tick = int(round(end_ns * ticks_per_second / 1_000_000_000.0))
        if end_tick <= start_tick:
            end_tick = start_tick + 1

        velocity = int(hypothesis.get("velocity", 90))
        velocity = max(1, min(127, velocity))
        events.append((start_tick, 1, bytes((0x90, key, velocity))))
        events.append((end_tick, 0, bytes((0x80, key, 0))))
        projections.append({
            "hypothesis_id": hypothesis.get("id"),
            "midi_key": key,
            "source_pitch_cents_a4": source_cents,
            "projected_pitch_cents_a4": projected_cents,
            "projection_error_cents": error_cents,
            "start_tick": start_tick,
            "end_tick": end_tick,
            "velocity": velocity,
        })

    events.sort(key=lambda event: (event[0], event[1]))
    track = bytearray()
    previous_tick = 0
    for tick, _priority, payload in events:
        track.extend(encode_vlq(tick - previous_tick))
        track.extend(payload)
        previous_tick = tick

    track.extend(b"\x00\xFF\x2F\x00")
    header = b"MThd" + (6).to_bytes(4, "big") + (0).to_bytes(2, "big")
    header += (1).to_bytes(2, "big") + ppq.to_bytes(2, "big")
    track_chunk = b"MTrk" + len(track).to_bytes(4, "big") + bytes(track)
    report = {
        "format": "MIDI 1.0 SMF Type 0",
        "tempo_bpm": tempo_bpm,
        "ppq": ppq,
        "note_count": len(projections),
        "projection": projections,
        "losses": [
            "Continuous pitch curves are reduced to one nearest equal-tempered MIDI key per hypothesis.",
            "Pitch bend, MPE, per-note expression, maqam tuning, and articulation are not exported.",
            "This exporter consumes experimental hypotheses directly, not UMEM.",
        ],
    }
    return header + track_chunk, report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--hypotheses-json", type=Path, required=True)
    parser.add_argument("--output-midi", type=Path, required=True)
    parser.add_argument("--output-report", type=Path, required=True)
    parser.add_argument("--tempo-bpm", type=float, default=120.0)
    parser.add_argument("--ppq", type=int, default=480)
    args = parser.parse_args()

    try:
        source = json.loads(args.hypotheses_json.read_text(encoding="utf-8"))
        if source.get("schema_version") != "hms.note_hypotheses.experimental.v0":
            raise ValueError("Unsupported note hypothesis document version")
        midi_bytes, report = build_midi(source["hypotheses"], args.tempo_bpm, args.ppq)
        args.output_midi.parent.mkdir(parents=True, exist_ok=True)
        args.output_report.parent.mkdir(parents=True, exist_ok=True)
        args.output_midi.write_bytes(midi_bytes)
        args.output_report.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    except (OSError, json.JSONDecodeError, KeyError, TypeError, ValueError) as error:
        raise SystemExit(f"Unable to export experimental MIDI: {error}") from error

    print(json.dumps(report, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
