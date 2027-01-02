# HMS Universal MIDI Composition Pipeline

**Status:** Experimental end-to-end offline C++ composition/export pipeline; not yet connected to the VST3/Studio UI or a MIDI file import dialog.

## Pipeline

The pipeline accepts an already captured/imported note sequence and selected instrument profiles, then:

1. generates a maqam-scale chord progression when chord or bass lanes are requested;
2. generates an independent counter-melody when requested;
3. builds lead, chord, counter-melody, bass and optional percussion arrangement lanes using the existing MultiInstrumentArrangementEngine;
4. projects all lanes through MultiTrackMidiProjector, including profile-aware microtonal MIDI expression;
5. encodes a Type-1 Standard MIDI File byte buffer using StandardMidiFileWriter.

The output is a byte vector. The pipeline does not write to disk; the caller should use the existing worker/atomic-export path for file creation.

## Guarantees

- Runs as an offline worker/control-thread operation, never in the real-time audio callback.
- Source melody is not modified.
- Each role uses an explicit instrument profile and a unique MIDI channel; channel collisions are rejected.
- Invalid profiles, unsupported parameters or failed generation abort the transaction and clear output bytes.
- The existing MIDI projector/writer are reused; no parallel MIDI encoding path is introduced.

## Current limitations

The first version uses rule-based chord and counter-line generation. It does not yet query the local Knowledge Pack/MIDI retrieval engine, provide style-aware orchestration, import Standard MIDI Files into this request, or expose a Studio UI workflow. It is an end-to-end core slice, not a complete commercial composition application.
