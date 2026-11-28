# HMS — Module Map

**Status:** Planned boundaries; implementation is not implied.

| ID | Module | Responsibility |
|---|---|---|
| HMS-00 | Product & Configuration | Versioned settings and feature policies |
| HMS-01 | Audio I/O | Device/file input and format normalization |
| HMS-02 | Audio Preprocessing | Level, channel, filtering, optional denoising |
| HMS-03 | Pitch Analysis | F0, pitch trajectory, confidence, voicing |
| HMS-04 | Temporal Analysis | Onsets, offsets, durations, phrase boundaries |
| HMS-05 | Expression Analysis | Vibrato, pitch bend, dynamics, articulation cues |
| HMS-06 | Maqam Intelligence | Maqam, tonic, tuning, interpretation policies |
| HMS-07 | Musical Event Inference | Candidate musical events from features |
| HMS-08 | UMEM | Canonical event and expression contracts |
| HMS-09 | Live Runtime | Streaming scheduler, buffers, latency, overload |
| HMS-10 | Offline Runtime | Batch and multi-pass processing |
| HMS-11 | Drawing Engine | Gesture geometry to pitch/time/expression |
| HMS-12 | MIDI I/O | MIDI file export and live MIDI |
| HMS-13 | DAW/Plugin Adapters | Host integration, transport, routing |
| HMS-14 | Instrument Performance Mapping | Instrument-aware articulation/expression |
| HMS-15 | UI & Workflow | Capture, editing, visualization, configuration |
| HMS-16 | Diagnostics & Evaluation | Metrics, logs, benchmarks, regression fixtures |

## Dependency direction
Input and analysis produce evidence/features. Musical intelligence interprets them. UMEM is the stable boundary between interpretation and output. Output adapters consume UMEM and do not call analysis internals. Shared contracts remain independent of UI and DAW SDKs.

## First vertical slice
Audio file/microphone input → monophonic pitch estimates with confidence → note-event inference → UMEM → MIDI export → objective evaluation.

Live mode and plugin integration follow only after an offline baseline is measurable. Experimental prototypes must remain labeled experimental.
