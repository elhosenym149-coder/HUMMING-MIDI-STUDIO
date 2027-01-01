#!/usr/bin/env python3
"""Read-only, content-based Standard MIDI File indexer for HMS Knowledge Library.

Only user-selected files/directories are scanned. Source MIDI files are never
modified. Rights remain unknown and production use remains disabled unless a
separate, reviewed licensing workflow explicitly establishes otherwise.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import statistics
import sys
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any


INDEX_SCHEMA = "hms.midi_knowledge_index.v1"
MAX_FILE_BYTES = 64 * 1024 * 1024
MAX_TRACKS = 256
MAX_NOTES_PER_TRACK = 2_000_000


class MidiParseError(ValueError):
    """Raised when a Standard MIDI File is malformed or unsupported."""


def _read_vlq(data: bytes, pos: int, end: int) -> tuple[int, int]:
    value = 0
    for _ in range(4):
        if pos >= end:
            raise MidiParseError("truncated variable-length quantity")
        byte = data[pos]
        pos += 1
        value = (value << 7) | (byte & 0x7F)
        if not byte & 0x80:
            return value, pos
    raise MidiParseError("variable-length quantity exceeds four bytes")


def _read_track(data: bytes, track_number: int) -> dict[str, Any]:
    if len(data) < 8 or data[:4] != b"MTrk":
        raise MidiParseError(f"track {track_number}: missing MTrk chunk")
    length = int.from_bytes(data[4:8], "big")
    start, end = 8, 8 + length
    if end != len(data):
        raise MidiParseError(f"track {track_number}: chunk length mismatch")

    pos = start
    tick = 0
    running_status: int | None = None
    track_name = ""
    notes: list[dict[str, int]] = []
    active: dict[tuple[int, int], list[tuple[int, int]]] = defaultdict(list)
    programs: dict[int, int] = {}
    channels: set[int] = set()
    pitch_bend_events = 0
    control_change_events = 0
    tempo_events: list[dict[str, int]] = []
    meter_events: list[dict[str, int]] = []
    key_signature_events: list[dict[str, int]] = []
    orphan_note_offs = 0
    note_on_count = 0
    ended = False

    while pos < end:
        delta, pos = _read_vlq(data, pos, end)
        tick += delta
        if pos >= end:
            raise MidiParseError(f"track {track_number}: missing event after delta")
        first = data[pos]
        if first == 0xFF:
            pos += 1
            if pos >= end:
                raise MidiParseError(f"track {track_number}: truncated meta event")
            meta_type = data[pos]
            pos += 1
            size, pos = _read_vlq(data, pos, end)
            if pos + size > end:
                raise MidiParseError(f"track {track_number}: truncated meta payload")
            payload = data[pos:pos + size]
            pos += size
            if meta_type == 0x03:
                track_name = payload.decode("utf-8", errors="replace")
            elif meta_type == 0x51 and size == 3:
                tempo_events.append({"tick": tick, "microseconds_per_quarter": int.from_bytes(payload, "big")})
            elif meta_type == 0x58 and size >= 2:
                meter_events.append({"tick": tick, "numerator": payload[0], "denominator": 1 << payload[1]})
            elif meta_type == 0x59 and size >= 2:
                key_signature_events.append({"tick": tick, "sf": int.from_bytes(payload[:1], "big", signed=True), "minor": payload[1]})
            elif meta_type == 0x2F:
                ended = True
                break
            continue
        if first in (0xF0, 0xF7):
            running_status = None
            pos += 1
            size, pos = _read_vlq(data, pos, end)
            if pos + size > end:
                raise MidiParseError(f"track {track_number}: truncated SysEx payload")
            pos += size
            continue

        if first & 0x80:
            status = first
            pos += 1
            if status >= 0xF0:
                raise MidiParseError(f"track {track_number}: unsupported system status 0x{status:02x}")
            running_status = status
        else:
            if running_status is None:
                raise MidiParseError(f"track {track_number}: data byte without running status")
            status = running_status

        event_type = status & 0xF0
        channel = status & 0x0F
        channels.add(channel)
        data_count = 1 if event_type in (0xC0, 0xD0) else 2
        if pos + data_count > end:
            raise MidiParseError(f"track {track_number}: truncated channel event")
        values = data[pos:pos + data_count]
        if any(value & 0x80 for value in values):
            raise MidiParseError(f"track {track_number}: invalid channel data byte")
        pos += data_count

        if event_type == 0xC0:
            programs[channel] = values[0]
        elif event_type == 0xE0:
            pitch_bend_events += 1
        elif event_type == 0xB0:
            control_change_events += 1
        elif event_type == 0x90 or event_type == 0x80:
            note, velocity = values[0], values[1]
            is_on = event_type == 0x90 and velocity > 0
            key = (channel, note)
            if is_on:
                if note_on_count >= MAX_NOTES_PER_TRACK:
                    raise MidiParseError(f"track {track_number}: note limit exceeded")
                note_on_count += 1
                active[key].append((tick, velocity))
            else:
                if active[key]:
                    start_tick, start_velocity = active[key].pop(0)
                    notes.append({
                        "start_tick": start_tick,
                        "duration_ticks": max(0, tick - start_tick),
                        "note": note,
                        "velocity": start_velocity,
                        "channel": channel,
                    })
                    if not active[key]:
                        del active[key]
                else:
                    orphan_note_offs += 1

    dangling_notes = sum(len(items) for items in active.values())
    if dangling_notes:
        for (channel, note), starts in active.items():
            for start_tick, velocity in starts:
                notes.append({
                    "start_tick": start_tick,
                    "duration_ticks": max(0, tick - start_tick),
                    "note": note,
                    "velocity": velocity,
                    "channel": channel,
                })
    notes.sort(key=lambda item: (item["start_tick"], item["note"], item["channel"]))
    return {
        "track_number": track_number,
        "track_name": track_name,
        "end_tick": tick,
        "notes": notes,
        "programs": programs,
        "channels": sorted(channels),
        "pitch_bend_events": pitch_bend_events,
        "control_change_events": control_change_events,
        "tempo_events": tempo_events,
        "meter_events": meter_events,
        "key_signature_events": key_signature_events,
        "orphan_note_offs": orphan_note_offs,
        "dangling_note_ons": dangling_notes,
        "end_of_track_seen": ended,
    }


def _tick_to_seconds(tick: int, ppqn: int, tempos: list[dict[str, int]]) -> float:
    ordered = sorted(tempos, key=lambda item: item["tick"])
    current_tick = 0
    micros_per_quarter = 500_000
    seconds = 0.0
    for event in ordered:
        event_tick = min(tick, event["tick"])
        if event_tick > current_tick:
            seconds += (event_tick - current_tick) * micros_per_quarter / (ppqn * 1_000_000.0)
            current_tick = event_tick
        micros_per_quarter = event["microseconds_per_quarter"]
        if current_tick >= tick:
            break
    if tick > current_tick:
        seconds += (tick - current_tick) * micros_per_quarter / (ppqn * 1_000_000.0)
    return seconds


def _track_summary(track: dict[str, Any], ppqn: int) -> dict[str, Any]:
    notes = track["notes"]
    pitches = [item["note"] for item in notes]
    velocities = [item["velocity"] for item in notes]
    durations = [item["duration_ticks"] for item in notes]
    onsets = sorted({item["start_tick"] for item in notes})
    pitch_classes = Counter(pitch % 12 for pitch in pitches)
    intervals = [b - a for a, b in zip(pitches, pitches[1:])]
    motifs: Counter[tuple[int, ...]] = Counter(
        tuple(intervals[i:i + 3]) for i in range(max(0, len(intervals) - 2))
    )
    repeated_motifs = [
        {"semitone_intervals": list(motif), "occurrences": count}
        for motif, count in motifs.most_common(5) if count > 1
    ]
    simultaneous: dict[int, set[int]] = defaultdict(set)
    for item in notes:
        simultaneous[item["start_tick"]].add(item["note"] % 12)
    chord_sets = Counter(
        tuple(sorted(pcs)) for pcs in simultaneous.values() if len(pcs) >= 3
    )
    if 9 in track["channels"]:
        role = "percussion_channel_candidate"
    elif any(len(pcs) >= 3 for pcs in simultaneous.values()):
        role = "polyphonic_or_chordal_candidate"
    else:
        role = "monophonic_or_melodic_candidate"

    return {
        "track_number": track["track_number"],
        "track_name": track["track_name"],
        "role_candidate": role,
        "channels": track["channels"],
        "programs": track["programs"],
        "note_count": len(notes),
        "pitch_range_midi": [min(pitches), max(pitches)] if pitches else None,
        "pitch_class_histogram": {str(k): pitch_classes[k] for k in sorted(pitch_classes)},
        "mean_velocity": round(statistics.fmean(velocities), 3) if velocities else None,
        "median_duration_ticks": statistics.median(durations) if durations else None,
        "unique_onsets": len(onsets),
        "onset_intervals_ticks": [b - a for a, b in zip(onsets, onsets[1:])][:256],
        "repeated_interval_motifs": repeated_motifs,
        "simultaneous_pitch_class_sets": [
            {"pitch_classes": list(chord), "occurrences": count}
            for chord, count in chord_sets.most_common(8)
        ],
        "pitch_bend_event_count": track["pitch_bend_events"],
        "control_change_event_count": track["control_change_events"],
        "orphan_note_offs": track["orphan_note_offs"],
        "dangling_note_ons": track["dangling_note_ons"],
    }


def index_midi_bytes(raw: bytes, source_name: str = "memory.mid") -> dict[str, Any]:
    if len(raw) > MAX_FILE_BYTES:
        raise MidiParseError("file exceeds 64 MiB safety limit")
    if len(raw) < 14 or raw[:4] != b"MThd":
        raise MidiParseError("missing Standard MIDI File MThd header")
    header_length = int.from_bytes(raw[4:8], "big")
    if header_length < 6 or 8 + header_length > len(raw):
        raise MidiParseError("invalid MIDI header length")
    midi_format = int.from_bytes(raw[8:10], "big")
    track_count = int.from_bytes(raw[10:12], "big")
    division = int.from_bytes(raw[12:14], "big")
    if midi_format not in (0, 1):
        raise MidiParseError("only SMF format 0 and 1 are supported")
    if track_count < 1 or track_count > MAX_TRACKS:
        raise MidiParseError("track count outside supported safety limits")
    if division & 0x8000 or division == 0:
        raise MidiParseError("SMPTE or zero time division is not supported; PPQN required")
    if midi_format == 0 and track_count != 1:
        raise MidiParseError("SMF format 0 must contain exactly one track")

    pos = 8 + header_length
    tracks = []
    for number in range(track_count):
        if pos + 8 > len(raw):
            raise MidiParseError(f"missing track chunk {number}")
        chunk_length = int.from_bytes(raw[pos + 4:pos + 8], "big")
        chunk_end = pos + 8 + chunk_length
        if chunk_end > len(raw):
            raise MidiParseError(f"truncated track chunk {number}")
        tracks.append(_read_track(raw[pos:chunk_end], number))
        pos = chunk_end
    if pos != len(raw):
        raise MidiParseError("unexpected trailing bytes after declared tracks")

    tempo_map = [event for track in tracks for event in track["tempo_events"]]
    meter_map = [event for track in tracks for event in track["meter_events"]]
    key_signatures = [event for track in tracks for event in track["key_signature_events"]]
    tempo_map.sort(key=lambda item: item["tick"])
    meter_map.sort(key=lambda item: item["tick"])
    total_ticks = max(track["end_tick"] for track in tracks)
    duration_seconds = _tick_to_seconds(total_ticks, division, tempo_map)
    summaries = [_track_summary(track, division) for track in tracks]
    return {
        "schema_version": INDEX_SCHEMA,
        "source": {
            "name": source_name,
            "sha256": hashlib.sha256(raw).hexdigest(),
            "size_bytes": len(raw),
            "original_modified": False,
            "license_status": "unknown",
            "production_use_allowed": False,
        },
        "midi": {
            "format": midi_format,
            "track_count": track_count,
            "ticks_per_quarter": division,
            "duration_ticks": total_ticks,
            "duration_seconds": round(duration_seconds, 6),
            "tempo_map": tempo_map,
            "meter_map": meter_map,
            "key_signature_metadata": key_signatures,
            "key_signature_is_not_musical_proof": True,
        },
        "tracks": summaries,
        "warnings": [
            "Instrument and role labels are content-based candidates, not verified identities.",
            "Key-signature metadata is not proof of a key or maqam.",
            "No maqam, chord progression, style, or license is inferred as certain.",
            "Microtonal evidence is limited to observed pitch-bend event presence; bend curves are not decoded here.",
        ],
    }


def index_midi_file(path: Path) -> dict[str, Any]:
    try:
        if path.stat().st_size > MAX_FILE_BYTES:
            raise MidiParseError("file exceeds 64 MiB safety limit")
        raw = path.read_bytes()
    except OSError as exc:
        raise MidiParseError(f"cannot read {path}: {exc}") from exc
    result = index_midi_bytes(raw, str(path))
    result["source"]["sha256"] = hashlib.sha256(raw).hexdigest()
    return result


def scan_selected_path(path: Path) -> dict[str, Any]:
    if not path.exists():
        raise MidiParseError(f"selected path does not exist: {path}")
    candidates = [path] if path.is_file() else sorted(
        (item for item in path.rglob("*") if item.is_file() and item.suffix.lower() in (".mid", ".midi")),
        key=lambda item: str(item).casefold(),
    )
    if path.is_file() and path.suffix.lower() not in (".mid", ".midi"):
        raise MidiParseError("selected file must use .mid or .midi extension")

    entries = []
    errors = []
    seen_hashes: dict[str, str] = {}
    for candidate in candidates:
        try:
            entry = index_midi_file(candidate)
            digest = entry["source"]["sha256"]
            if digest in seen_hashes:
                entry["duplicate_of"] = seen_hashes[digest]
            else:
                seen_hashes[digest] = str(candidate)
            entries.append(entry)
        except MidiParseError as exc:
            errors.append({"path": str(candidate), "error": str(exc)})

    return {
        "schema_version": INDEX_SCHEMA,
        "selected_path": str(path),
        "files_indexed": len(entries),
        "duplicate_files": sum(1 for entry in entries if "duplicate_of" in entry),
        "errors": errors,
        "files": entries,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path, help="Explicitly selected MIDI file or folder")
    parser.add_argument("--output", type=Path, required=True, help="Write index JSON here")
    args = parser.parse_args(argv)
    try:
        index = scan_selected_path(args.path.expanduser())
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(index, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    except (OSError, MidiParseError) as exc:
        print(f"MIDI library indexing failed: {exc}", file=sys.stderr)
        return 2
    print(json.dumps({
        "files_indexed": index["files_indexed"],
        "duplicate_files": index["duplicate_files"],
        "errors": len(index["errors"]),
        "output": str(args.output),
    }, ensure_ascii=False, sort_keys=True))
    return 0 if not index["errors"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
