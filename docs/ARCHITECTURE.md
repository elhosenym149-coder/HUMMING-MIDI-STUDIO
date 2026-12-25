# HMS — Target System Architecture

**Status:** Proposed architecture baseline; not an implemented system.

## System shape
Input Adapters (audio / gesture / MIDI / brief) → Audio/Gesture/MIDI Analysis → Musical Interpretation → Knowledge Retrieval → Composition & Transformation Planner → UMEM / Arrangement Contract → Output Adapters.

Configuration, diagnostics, provenance, and evaluation are cross-cutting services. Live and offline paths share domain contracts but have separate execution policies.

## Logical layers
1. **Input adapters:** microphone/audio devices, imported files, drawing gestures, and supported host input.
2. **Signal processing:** channel/sample-rate handling, level monitoring, optional filtering/denoising, frame scheduling.
3. **Analysis engines:** F0/pitch confidence, pitch trajectory, voicing, onset/offset, duration, vibrato; future polyphonic analysis and source separation.
4. **Musical intelligence:** phrase and note inference, maqam/tonic context, microtonal interpretation, Strict / Expressive / Raw policies, rhythm and articulation.
5. **UMEM:** canonical representation for continuous pitch and expressive events.
6. **Knowledge retrieval:** versioned local Knowledge Packs and content-indexed MIDI patterns with provenance, review and license controls.
7. **Composition and transformation:** maqam/tonic constraints, chord/voice-leading, independent counter-line, role-specific accompaniment, controlled variation and non-destructive MIDI transformation.
8. **Runtime/output:** MIDI file export, live MIDI, DAW/plugin adapter, instrument performance mapping.

## Live versus offline
- Offline prioritizes analysis quality, repeatability, and contextual/multi-pass inference.
- Live prioritizes bounded buffering, predictable latency, streaming state, overload behavior, and explicit latency reporting.
- An offline algorithm is not assumed suitable for live use without redesign and measurement.

## Design boundaries
- Signal processing does not depend on maqam policy.
- Pitch estimation retains raw trajectories and confidence.
- Maqam interpretation does not destroy raw estimates.
- UMEM does not depend on a DAW SDK.
- MIDI/DAW adapters do not own musical inference.
- Instrument sound generation is separate from performance extraction.
- Knowledge retrieval supplies sourced candidates; it does not overwrite detected events or user-locked musical intent.
- Composition/transformation are separate from transcription: generated accompaniment is never presented as something the performer actually played.
- MIDI-library ingestion is local, user-selected and license-aware; originals remain immutable.
- UI state is not canonical musical data.

## Contract requirements
Every module documents types, units, time bases, coordinate conventions, uncertainty, errors, threading/real-time constraints, configuration versions, and deterministic tests.

## Technology selection
C++, JUCE, plugin formats, pitch libraries, ML runtimes, and audio dependencies remain candidates until functional fit, alternatives, platform compatibility, benchmarks, license, security, and maintenance are reviewed.

No production modules or runtime behavior are claimed to exist.
