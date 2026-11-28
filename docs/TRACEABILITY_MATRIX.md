# HMS — Requirements Traceability Matrix

**Status:** Initial mapping; update as architecture and implementation evolve.

| Requirement group | Requirement IDs | Primary modules | Verification layer |
|---|---|---|---|
| Audio acquisition and metadata | HMS-REQ-001, 002 | HMS-01, HMS-02, HMS-16 | Import/device integration, metadata tests |
| Pitch and monophonic transcription | HMS-REQ-003, 004, 005, 006, 007 | HMS-03, HMS-04, HMS-05, HMS-07, HMS-08 | Unit, signal, annotated corpus, musical review |
| Polyphony and harmony | HMS-REQ-008 | Future HMS-03/HMS-07 extensions | Multi-pitch corpus benchmark |
| Raw/interpreted pitch and maqam | HMS-REQ-010, 011, 012, 013, 014 | HMS-06, HMS-07, HMS-08 | Maqam fixtures, tuning and round-trip tests |
| MIDI and DAW | HMS-REQ-020, 021, 022, 023 | HMS-12, HMS-13, HMS-14 | MIDI parser, playback, host compatibility |
| Live runtime | HMS-REQ-030, 031, 032 | HMS-01, HMS-03, HMS-07, HMS-09, HMS-12, HMS-16 | Streaming, latency, overload, endurance |
| Drawing | HMS-REQ-040, 041, 042 | HMS-11, HMS-08 | Deterministic gesture fixtures, usability |
| Cross-cutting architecture and governance | HMS-REQ-050–055 | HMS-00, HMS-08, HMS-16 and all module boundaries | Dependency review, provenance, QA audit |

## Current experimental evidence (not requirement completion)
- HMS-REQ-001/002: experimental mono PCM16 WAV reader and source metadata path tested on synthetic WAV fixtures; production input support is not complete.
- HMS-REQ-003/005: experimental YIN pitch and continuous trajectory checks pass on synthetic tone, harmonic, glide, and vibrato fixtures; no human-humming accuracy claim.
- HMS-REQ-050/054/055: framework-independent C++17 experiment, dependency review records, and evidence policy are present; production architecture/dependency adoption remains subject to ADR review.

## Change rule
When a requirement changes, update its acceptance evidence, module mapping, test references, and roadmap stage in the same change. When a module boundary changes, review all mapped requirements and downstream consumers.
