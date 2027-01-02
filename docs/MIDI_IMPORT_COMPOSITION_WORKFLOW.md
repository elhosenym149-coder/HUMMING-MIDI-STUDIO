# HMS MIDI Import to Composition Workflow

**Status:** Experimental offline adapter connecting the Standard MIDI File reader, maqam transformer and universal composition/export pipeline. No UI file picker or track-selection screen is connected yet.

## Workflow

1. Decode an in-memory Standard MIDI File with the bounded Type 0/1 reader.
2. Require an explicit source track index; do not merge all tracks or guess the melody from filenames.
3. Extract that track's note events and preserve its timing, duration, velocity and articulation fields.
4. Optionally transform the selected line to a cents-based maqam/scale and optional target-melody anchor.
5. Feed the resulting note sequence into the universal multi-role composition pipeline.
6. Return a new Type-1 MIDI byte buffer and import/composition summary.

## Safety

- Source MIDI bytes and source notes are never modified.
- Invalid track selection or transform constraints fail without publishing output.
- Import warnings, including raw pitch-bend events not yet applied to per-note cents, are carried into the summary.
- Output uses the existing arrangement engine, MIDI projector and StandardMidiFileWriter.

## Current limitations

The adapter does not yet preserve all original MIDI tracks/controllers in the output; it composes a new arrangement from one explicitly selected note track. It does not decode sustain pedal, RPN/MPE or pitch-bend curves into note-level microtonal data. The user interface must provide track selection, preview and source/output comparison before this can be treated as a finished user workflow.
