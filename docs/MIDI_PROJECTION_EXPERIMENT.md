# HMS — Experimental MIDI Projection

**Status:** Experimental adapter and independent parse-back integration test passed on Windows and Ubuntu CI. Not a production MIDI exporter.

## Pipeline
Synthetic PCM16 WAV → experimental YIN F0 trajectory → gap-based uncommitted note hypotheses → MIDI 1.0 SMF Type 0 → independent parse-back test.

## Current projection
- One MIDI track, PPQ 480, tempo 120 BPM.
- Note-on/note-off events from hypothesis start/end times.
- Nearest equal-tempered semitone from continuous cents relative to A4.
- A pitch-projection error is recorded for each note.
- Variable-length delta times and tempo metadata are written without an external MIDI library.

## Synthetic target
The two-note fixture should produce:
- 220 Hz → MIDI key 57 (A3).
- 330 Hz → MIDI key 64 (E4).

The test parses the generated SMF bytes independently, checks header/track/timing, pairs note-on/off events, verifies the expected keys and positive durations, and confirms the loss report is present.

Successful CI run: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46179218283

Observed synthetic output at 120 BPM / PPQ 480:
- MIDI key 57: tick 0 to 368.
- MIDI key 64: tick 502 to 903.
- Projection errors: -0.008 cents and -1.985 cents respectively.

## Explicit losses and limits
- Continuous pitch curves are not exported; each hypothesis is reduced to one nearest MIDI key.
- No pitch bend, MPE, per-note expression, maqam tuning, articulation, or velocity inference.
- The exporter consumes experimental hypotheses directly, not UMEM.
- The result has not been imported or auditioned in FL Studio.
- This does not establish human-humming-to-MIDI accuracy.

## Production promotion gate
A production exporter must consume a validated UMEM document, preserve source UMEM unchanged, report every lossy projection, and be tested with MIDI parser round trips and actual FL Studio import/playback.
