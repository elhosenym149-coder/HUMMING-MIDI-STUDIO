# HMS — Data Flow & Universal Musical Event Model

**Status:** Conceptual contract; schema not yet implemented.

## Offline voice-to-MIDI
1. Acquire audio and source metadata.
2. Normalize sample format, channel layout, and timing.
3. Preprocess conservatively while preserving original audio.
4. Estimate pitch trajectory, voicing, confidence, and temporal features.
5. Infer candidate notes and expressive events.
6. Apply maqam, tonic, and interpretation policy without overwriting raw estimates.
7. Emit UMEM events with provenance and confidence.
8. Export MIDI and optional analysis report.
9. Evaluate against annotated references and listening tests.

## Live path
Capture bounded audio blocks → maintain streaming state → emit timestamped estimates → infer events with bounded look-ahead → schedule MIDI → report latency, dropped blocks, and confidence degradation.

Live and offline paths share event semantics but may use different algorithms and scheduling.

## Drawing path
Receive gesture points → normalize coordinates and timing → map X to musical time and Y to pitch → interpret curves/discontinuities/gesture speed → apply optional maqam constraints → emit UMEM and preview/export. Mapping conventions must be explicit and reproducible.

## UMEM requirements
- Stable event and track identifiers.
- Absolute and/or musical time with explicit units.
- Duration and event boundaries.
- Continuous pitch representation (frequency or high-resolution pitch units), plus optional MIDI key approximation.
- Pitch trajectories, pitch bend, and per-note expression.
- Velocity/dynamics and controller-like events.
- Articulation and instrument-performance hints.
- Track/channel/voice association.
- Maqam context and tuning reference.
- Confidence, uncertainty, and source provenance.
- Interpretation policy and algorithm/configuration version.
- Tempo and meter context where needed.

## Microtonal rule
Integer MIDI note numbers are an output compatibility layer, not canonical pitch truth. Internal data must retain sufficient resolution for quarter-tones and finer movement. Output may use pitch bend, MPE, channel allocation, or another strategy after compatibility testing.

## Open schema decisions
Canonical time base, primary pitch unit, curve interpolation, MPE/fallback strategy, maqam modulation representation, and serialization/version migration require explicit ADRs before schema freeze.
