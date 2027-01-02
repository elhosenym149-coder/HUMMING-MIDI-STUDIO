# HMS Maqam MIDI Transformer

**Status:** Experimental non-destructive C++ transformation core; not yet connected to Studio UI or Knowledge Pack retrieval.

The first implementation maps a source MIDI note sequence to a selected cents-based scale/maqam using tonic, output register, and a maximum pitch-adjustment gate. Optional target-melody alignment applies a global transposition so the first source note aligns to the first target note before scale mapping.

## Non-destructive guarantees
- Source notes are never modified; output is a separate vector.
- Sample position, duration, velocity, articulation and confidence are retained.
- Only pitch is transformed.
- Notes outside the allowed adjustment or register are counted and omitted.
- Invalid input clears output and returns failure.

## Current limitations
This is a note-level pitch mapper, not a complete Standard MIDI File import/export workflow. It does not yet provide phrase-by-phrase alignment, chord-aware voice leading, MPE-aware maqam inference, style-specific ornamentation, reviewed Knowledge Pack rules, or a Studio preview/diff/undo interface.

The next integration step is to connect this note-level transformation to MIDI import/export, preserve immutable source snapshots, and show a per-note change preview before committing a transformed take.
