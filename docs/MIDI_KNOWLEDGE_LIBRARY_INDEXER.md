# HMS MIDI Knowledge Library Indexer

**Status:** Read-only experimental indexer implemented; not yet connected to the VST3 or Studio runtime.

## Run

Choose a specific MIDI file or folder. HMS does not scan arbitrary disks.

```powershell
python tools/midi_knowledge_indexer.py "D:\\MIDI-Libraries" --output build\\midi-library-index.json
```

Or index one file:

```powershell
python tools/midi_knowledge_indexer.py "D:\\MIDI-Libraries\\phrase.mid" --output build\\phrase-index.json
```

The source files are read-only. The tool writes a separate JSON index.

## What it reads from MIDI contents

- SMF format 0 and 1, PPQN timing, track names, channel/program events;
- note on/off events, pitch range, pitch-class histogram, velocity and duration summaries;
- onset intervals and repeated short interval motifs;
- simultaneous pitch-class groups as chord-like evidence, not confirmed chord labels;
- tempo and time-signature maps;
- key-signature metadata, clearly separated from actual musical proof;
- presence/count of pitch-bend and controller events;
- SHA-256 hashes and duplicate-file detection.

Instrument/role guesses are labeled candidates. Pitch-bend presence is not full microtonal decoding. The indexer does not claim maqam, chord progression, style or instrument identity with certainty.

## Safety boundaries

- Only the user-selected path is scanned.
- Maximum file size is 64 MiB; format 0/1 and PPQN timing are required.
- Source files are never rewritten.
- License state defaults to unknown and production use defaults to disabled.
- Duplicate detection is hash-based; it does not delete or merge files.
- Corrupt/unsupported files are reported in the index error list.
- No remote downloads, network calls or automatic disk-wide scans occur.

## Current limitations

This first parser does not yet decode complete tempo-sensitive phrase grammar, sustain-pedal note extension, full pitch-bend curves, MPE, RPN tuning, instrument-specific articulation, or reliable style/maqam classification. It is an indexing foundation only. Future work will add richer analysis and connect approved records to the local Knowledge Pack retrieval layer and the existing HMS arrangement engine.
