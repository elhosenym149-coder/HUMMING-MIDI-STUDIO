#!/usr/bin/env python3
"""Verify the experimental synthetic audio-to-MIDI projection end to end."""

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


def read_vlq(data: bytes, offset: int) -> tuple[int, int]:
    value = 0
    while True:
        if offset >= len(data):
            raise ValueError("Unexpected end of MIDI data in variable-length quantity")
        byte = data[offset]
        offset += 1
        value = (value << 7) | (byte & 0x7F)
        if not (byte & 0x80):
            return value, offset


def parse_type0_notes(data: bytes) -> tuple[int, int, list[tuple[int, int, int]]]:
    if data[:4] != b"MThd" or int.from_bytes(data[4:8], "big") != 6:
        raise ValueError("Invalid MIDI header")
    format_type = int.from_bytes(data[8:10], "big")
    track_count = int.from_bytes(data[10:12], "big")
    ppq = int.from_bytes(data[12:14], "big")
    if format_type != 0 or track_count != 1:
        raise ValueError("Expected MIDI Type 0 with one track")
    if data[14:18] != b"MTrk":
        raise ValueError("Missing MIDI track chunk")
    track_length = int.from_bytes(data[18:22], "big")
    track = data[22:22 + track_length]
    if len(track) != track_length:
        raise ValueError("Truncated MIDI track")

    offset = 0
    absolute_tick = 0
    active: dict[int, list[int]] = {}
    notes: list[tuple[int, int, int]] = []
    saw_tempo = False

    while offset < len(track):
        delta, offset = read_vlq(track, offset)
        absolute_tick += delta
        if offset >= len(track):
            raise ValueError("Missing MIDI event status")
        status = track[offset]
        offset += 1

        if status == 0xFF:
            if offset >= len(track):
                raise ValueError("Truncated MIDI meta event")
            meta_type = track[offset]
            offset += 1
            length, offset = read_vlq(track, offset)
            payload = track[offset:offset + length]
            if len(payload) != length:
                raise ValueError("Truncated MIDI meta payload")
            offset += length
            if meta_type == 0x51 and length == 3:
                saw_tempo = True
            if meta_type == 0x2F:
                break
            continue

        if status not in (0x80, 0x90) or offset + 2 > len(track):
            raise ValueError(f"Unsupported or truncated MIDI event: {status:#x}")
        key = track[offset]
        velocity = track[offset + 1]
        offset += 2
        if status == 0x90 and velocity > 0:
            active.setdefault(key, []).append(absolute_tick)
        else:
            starts = active.get(key, [])
            if not starts:
                raise ValueError(f"Note-off without note-on for key {key}")
            start_tick = starts.pop(0)
            notes.append((key, start_tick, absolute_tick))

    if active and any(starts for starts in active.values()):
        raise ValueError("MIDI contains unclosed note-on events")
    if not saw_tempo:
        raise ValueError("MIDI tempo meta event is missing")
    return ppq, track_count, notes


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture-dir", type=Path, required=True)
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[1]
    probe = locate_probe(root)
    fixture = args.fixture_dir / "two_note_phrase.wav"
    trajectory = args.fixture_dir / "two_note_phrase.trajectory.json"
    hypotheses = args.fixture_dir / "two_note_phrase.hypotheses.json"
    midi_path = args.fixture_dir / "two_note_phrase.mid"
    report_path = args.fixture_dir / "two_note_phrase.midi-report.json"

    subprocess.run(
        [str(probe), "--input", str(fixture), "--trajectory-json", str(trajectory)],
        check=True,
        capture_output=True,
        text=True,
    )
    subprocess.run(
        [
            sys.executable,
            str(root / "tools" / "segment_note_hypotheses.py"),
            "--trajectory-json",
            str(trajectory),
            "--output",
            str(hypotheses),
        ],
        check=True,
        capture_output=True,
        text=True,
    )
    subprocess.run(
        [
            sys.executable,
            str(root / "tools" / "export_hypotheses_to_midi.py"),
            "--hypotheses-json",
            str(hypotheses),
            "--output-midi",
            str(midi_path),
            "--output-report",
            str(report_path),
        ],
        check=True,
        capture_output=True,
        text=True,
    )

    report = json.loads(report_path.read_text(encoding="utf-8"))
    midi = midi_path.read_bytes()
    ppq, track_count, notes = parse_type0_notes(midi)
    if report["note_count"] != 2 or len(notes) != 2:
        raise AssertionError(f"Expected two MIDI notes, report={report['note_count']} parsed={len(notes)}")
    if sorted(note[0] for note in notes) != [57, 64]:
        raise AssertionError(f"Unexpected MIDI keys: {notes}")
    if any(end_tick <= start_tick for _key, start_tick, end_tick in notes):
        raise AssertionError("MIDI note duration must be positive")
    if ppq != 480 or track_count != 1:
        raise AssertionError("Unexpected MIDI timing/header configuration")
    if any(abs(item["projection_error_cents"]) > 50.0 for item in report["projection"]):
        raise AssertionError("Nearest-semitone projection error exceeded 50 cents")
    if not any("Continuous pitch curves" in loss for loss in report["losses"]):
        raise AssertionError("Loss report must disclose continuous-pitch projection loss")

    print(json.dumps({
        "midi_format": report["format"],
        "ppq": ppq,
        "notes": [{"key": key, "start_tick": start, "end_tick": end} for key, start, end in notes],
        "projection_errors_cents": [round(item["projection_error_cents"], 3) for item in report["projection"]],
        "midi_bytes": len(midi),
    }, indent=2, sort_keys=True))
    print("Experimental audio-to-MIDI projection checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
