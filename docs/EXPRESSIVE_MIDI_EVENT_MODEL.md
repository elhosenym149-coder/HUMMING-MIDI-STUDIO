# HMS — Expressive MIDI Event Model (Design Draft)

**Status:** Design proposal only. This document does not define or freeze UMEM, does not claim a production MIDI exporter, and does not select a production pitch estimator.

## 1. Purpose

Define the minimum expressive event information that HMS should preserve between audio analysis and editable MIDI output. The model must preserve musical intent that is lost by reducing a humming performance to rounded MIDI note numbers: continuous pitch movement, microtonal targets, vibrato, note boundaries, confidence, and source provenance.

The first implementation target is monophonic humming. Polyphonic transcription, chord inference, MPE orchestration, and instrument-specific performance rendering remain later stages.

## 2. Core separation

Keep three layers distinct:

1. **Observed pitch trajectory:** timestamped F0 samples (including unvoiced/invalid regions), confidence, and source-frame/sample references.
2. **Note hypotheses:** provisional note regions with start/end estimates, a pitch center/target, and links to the trajectory samples that support them.
3. **MIDI projection:** a reversible or explicitly lossy rendering of hypotheses and pitch curves into MIDI events under a named output profile.

A note hypothesis is not automatically a committed musical event. A MIDI projection must never overwrite or discard the underlying observed trajectory.

## 3. Minimum event concepts

A future event representation should be able to express:

- note_on / note_off: note identity, channel/voice, velocity, and absolute musical or source-time position.
- pitch_curve: ordered timestamp/value points, retaining expressive movement between note boundaries.
- pitch_target_cents: a pitch target expressed as cents relative to a documented reference, not only a rounded semitone.
- confidence: calibrated or explicitly uncalibrated confidence with method/version provenance.
- source_span: original audio sample/frame interval and analysis-frame mapping.
- articulation: optional legato, rearticulation, vibrato, glide, or unknown labels; labels remain hypotheses unless independently confirmed.
- provenance: estimator, segmentation method, configuration, and source recording identity/hash where policy permits.

Use integer nanoseconds or integer sample indices for source-time boundaries where possible. Avoid floating-point timestamps as identity keys. Define inclusive/exclusive interval conventions before serialization.

## 4. Pitch and microtonal representation

Store pitch internally as a continuous cents value (or frequency plus a documented reference) and derive a conventional MIDI note number only during projection.

For a reference frequency f_ref assigned to MIDI note n_ref:

midi_float = n_ref + 12 * log2(f / f_ref)

nearest_note = round(midi_float)

residual_cents = 100 * (midi_float - nearest_note)

The residual is expressive pitch information, not an error to be silently rounded away. Arabic maqam targets such as quarter-tone positions should be represented as explicit cents offsets/targets and not hard-coded as a single universal tuning system. Tuning context must be supplied by a named profile or session setting.

## 5. MIDI 1.0 projection constraints

MIDI 1.0 pitch bend is channel-wide, not independently attached to each note on the same channel. Therefore:

- The first exporter should target monophonic material on a dedicated channel.
- A bend range (for example, ±2 semitones) must be declared and configured; the numeric bend value is meaningless without that range.
- Emit pitch-bend reset/centering at safe boundaries to avoid leaking bends into subsequent notes.
- If simultaneous notes require different bends, do not place them on one ordinary MIDI 1.0 channel. Use separate channels where feasible or defer to an MPE-capable profile.
- Never claim polyphonic microtonal correctness from a single-channel MIDI 1.0 export.

The exact 14-bit pitch-bend mapping, RPN bend-range setup, event ordering at equal timestamps, and note-off/reset sequencing must be specified and tested in the exporter implementation.

## 6. Projection modes

Expose explicit modes rather than silently changing user intent:

- **Strict:** quantize note targets to the selected tuning grid; preserve note timing and optionally retain expressive curves only when requested.
- **Expressive:** retain pitch curves and microtonal residuals using the selected bend range and channel strategy.
- **Raw:** project the observed trajectory with minimal correction; retain uncertain regions as warnings or omitted events rather than inventing confident notes.

These are output policies, not analysis modes. The source trajectory and hypotheses remain available in every mode.

## 7. Timing and segmentation rules

- Preserve the continuous pitch curve across a legato boundary even when two note hypotheses are produced.
- A segmentation boundary must not automatically imply a pitch reset.
- Distinguish a pitch step, gradual glide, vibrato, and rearticulation; do not infer rearticulation solely from a pitch discontinuity.
- Represent boundary uncertainty (or at minimum a documented tolerance) separately from note duration.
- MIDI tick conversion must declare tempo and PPQ and must use deterministic rounding with accumulated-error control.

## 8. Validation plan

Before production use, tests should cover:

1. Constant-pitch note with clean onset/offset.
2. Continuous legato pitch step with two hypotheses and no artificial silence.
3. Gradual glide that remains one connected trajectory.
4. Vibrato retained without creating repeated notes.
5. A4 +50-cent target round-trips to the intended pitch within the configured bend resolution.
6. ±100-cent glide respects the configured bend range and does not clip silently.
7. Pitch-bend reset prevents carry-over to the next note.
8. Equal-time note-off, bend, and note-on ordering is deterministic.
9. Out-of-range bends produce explicit warnings or a documented fallback.
10. Exported MIDI is reopened and inspected in at least one target DAW; file creation alone is not DAW verification.

Synthetic fixtures are useful for deterministic regression tests, but human humming recordings with consent are required before making accuracy claims.

## 9. Open decisions (intentionally not frozen)

- Canonical UMEM schema and serialization format.
- Exact event field names and units at API boundaries.
- Whether pitch curves are stored densely, sparsely, or as references to trajectory objects.
- Calibration method for confidence.
- Tuning-profile representation for Arabic maqamat and user-defined tunings.
- MIDI 1.0 channel allocation policy and later MPE strategy.
- Tempo/beat-grid inference and source-time-to-tick conversion.
- Human annotation protocol and acceptance thresholds.

## 10. Acceptance boundary

This draft is accepted only as an engineering direction if reviewers agree that HMS must preserve continuous pitch and microtonal intent separately from rounded note numbers. It is not a production contract, implementation, benchmark, or release claim.
