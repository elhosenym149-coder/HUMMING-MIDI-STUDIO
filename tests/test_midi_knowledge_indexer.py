import tempfile
import unittest
from pathlib import Path

from tools.midi_knowledge_indexer import (
    MidiParseError,
    index_midi_bytes,
    scan_selected_path,
)


def vlq(value):
    buffer = value & 0x7F
    out = []
    while value >> 7:
        value >>= 7
        buffer <<= 8
        buffer |= ((value & 0x7F) | 0x80)
    while True:
        out.append(buffer & 0xFF)
        if buffer & 0x80:
            buffer >>= 8
        else:
            break
    return bytes(out)


def track_chunk(events):
    return b"MTrk" + len(events).to_bytes(4, "big") + events


def make_fixture():
    tempo = b"\x00\xff\x51\x03\x07\xa1\x20"
    meter = b"\x00\xff\x58\x04\x04\x02\x18\x08"
    key_sig = b"\x00\xff\x59\x02\x00\x00"
    track0 = track_chunk(tempo + meter + key_sig + b"\x00\xff\x2f\x00")

    name = b"\x00\xff\x03\x05Piano"
    program = b"\x00\xc0\x00"
    notes_on = (
        b"\x00\x90\x3c\x64"
        b"\x00\x90\x40\x5a"
        b"\x00\x90\x43\x50"
    )
    bend = b"\x00\xe0\x00\x40"
    notes_off = (
        vlq(480) + b"\x80\x3c\x00"
        + b"\x00\x80\x40\x00"
        + b"\x00\x80\x43\x00"
    )
    track1 = track_chunk(name + program + notes_on + bend + notes_off + b"\x00\xff\x2f\x00")
    header = b"MThd" + (6).to_bytes(4, "big") + b"\x00\x01\x00\x02\x01\xe0"
    return header + track0 + track1


class MidiKnowledgeIndexerTests(unittest.TestCase):
    def test_indexes_real_midi_content_not_filename(self):
        result = index_midi_bytes(make_fixture(), "misleading-name-oud.mid")
        self.assertEqual(result["schema_version"], "hms.midi_knowledge_index.v1")
        self.assertEqual(result["midi"]["format"], 1)
        self.assertEqual(result["midi"]["ticks_per_quarter"], 480)
        self.assertAlmostEqual(result["midi"]["duration_seconds"], 0.5)
        self.assertEqual(result["midi"]["tempo_map"][0]["microseconds_per_quarter"], 500000)
        piano = result["tracks"][1]
        self.assertEqual(piano["track_name"], "Piano")
        self.assertEqual(piano["programs"], {"0": 0} if isinstance(piano["programs"], dict) else {0: 0})
        self.assertEqual(piano["note_count"], 3)
        self.assertEqual(piano["pitch_range_midi"], [60, 67])
        self.assertEqual(piano["role_candidate"], "polyphonic_or_chordal_candidate")
        self.assertEqual(piano["pitch_bend_event_count"], 1)
        self.assertEqual(result["midi"]["key_signature_metadata"][0]["sf"], 0)
        self.assertTrue(result["midi"]["key_signature_is_not_musical_proof"])
        self.assertFalse(result["source"]["production_use_allowed"])

    def test_rejects_smpte_time_division(self):
        raw = make_fixture()
        bad = raw[:12] + b"\xe7\x28" + raw[14:]
        with self.assertRaisesRegex(MidiParseError, "SMPTE"):
            index_midi_bytes(bad)

    def test_rejects_format_two(self):
        raw = make_fixture()
        bad = raw[:8] + b"\x00\x02" + raw[10:]
        with self.assertRaisesRegex(MidiParseError, "format 0 and 1"):
            index_midi_bytes(bad)

    def test_rejects_truncated_track(self):
        raw = make_fixture()[:-2]
        with self.assertRaises(MidiParseError):
            index_midi_bytes(raw)

    def test_rejects_missing_running_status(self):
        header = b"MThd" + (6).to_bytes(4, "big") + b"\x00\x00\x00\x01\x01\xe0"
        track = track_chunk(b"\x00\x3c\x64\x00\xff\x2f\x00")
        with self.assertRaisesRegex(MidiParseError, "running status"):
            index_midi_bytes(header + track)

    def test_scan_is_explicit_and_detects_duplicates_by_hash(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            payload = make_fixture()
            (root / "first.mid").write_bytes(payload)
            (root / "copy.MIDI").write_bytes(payload)
            result = scan_selected_path(root)
            self.assertEqual(result["files_indexed"], 2)
            self.assertEqual(result["duplicate_files"], 1)
            self.assertIn("duplicate_of", result["files"][1])

    def test_non_midi_selected_file_is_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "notes.txt"
            path.write_text("not midi", encoding="utf-8")
            with self.assertRaisesRegex(MidiParseError, "extension"):
                scan_selected_path(path)

    def test_format_zero_requires_one_track(self):
        raw = make_fixture()
        header = raw[:8] + b"\x00\x00\x00\x01" + raw[12:14]
        with self.assertRaisesRegex(MidiParseError, "exactly one track"):
            index_midi_bytes(header + raw[14:])


if __name__ == "__main__":
    unittest.main()
