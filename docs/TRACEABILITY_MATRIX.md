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
| Universal composition and MIDI transformation | HMS-REQ-080–094 | HMS-06, HMS-08, HMS-12, HMS-14, HMS-15, HMS-16, HMS-17, HMS-18 | Pack/license validation, MIDI corpus indexing, harmony/voice-leading fixtures, locked-constraint tests, seeded variation, MIDI round-trip, musical review and host playback |
| Cross-cutting architecture and governance | HMS-REQ-050–055 | HMS-00, HMS-08, HMS-16 and all module boundaries | Dependency review, provenance, QA audit |

## Current experimental evidence (not requirement completion)
- HMS-REQ-001/002: experimental mono PCM16 WAV reader and source metadata path tested on synthetic WAV fixtures; production input support is not complete.
- HMS-REQ-003/005: experimental YIN pitch and continuous trajectory checks pass on synthetic tone, harmonic, glide, and vibrato fixtures; no human-humming accuracy claim.
- HMS-REQ-050/054/055: framework-independent C++17 experiment, dependency review records, and evidence policy are present; production architecture/dependency adoption remains subject to ADR review.

## Change rule
When a requirement changes, update its acceptance evidence, module mapping, test references, and roadmap stage in the same change. When a module boundary changes, review all mapped requirements and downstream consumers.


## Universal instrument and staged-release traceability (2026-12-25)

| Requirement IDs | Current code / documents | Current state | Required verification / next work |
|---|---|---|---|
| HMS-REQ-060–062 | `config/instruments/instrument_profiles.json`, `src/core/InstrumentProfile.h`, `src/core/InstrumentProfileCatalog.h`, `docs/INSTRUMENT_ICON_CATALOG.md` | Starter taxonomy/profile templates and selector scaffold exist; global coverage and profile-specific engines are not implemented. | Expand versioned global registry; test aliases, custom profiles and per-capability status. |
| HMS-REQ-063–066 | `src/dsp/PitchTracker.*`, `src/core/ExpressionExtractor.*`, `src/core/InstrumentProfile.h` | Monophonic live pitch path exists; broad instrument imitation, family-specific techniques and polyphonic support are not verified. | Family-specific annotated recordings, technique benchmarks, range/tuning and uncertainty tests. |
| HMS-REQ-067 | `src/core/MultiInstrumentArrangementEngine.h`, `tests/multi_instrument_arrangement_test.cpp` | Early offline role engine supports explicit harmony segments, bass roots, chordal/arpeggio roles and tempo-derived percussion presets (Maqsum 4/4, Saidi 4/4, Malfuf 2/4, Wahda 4/4 and Straight Pop 4/4) with configurable MIDI note maps; no complete style-aware instrument arrangement. | Add independent bass/chord/guitar generators, maqam-aware harmony, voicing, more regional groove variants, expressive percussion articulations and musical review. |
| HMS-REQ-068 | `src/core/PerformanceTakeMidiExporter.*`, `src/core/MultiTrackMidiProjector.h`, `src/core/StandardMidiFileWriter.*`, `tests/performance_take_midi_exporter_test.cpp` | New `encodeArrangement()` API projects generated arrangement lanes to separate named SMF Type 1 tracks. `PerformanceTakeMidiExportWorker::startArrangement()` now runs that export and disk write on its background thread, with worker regression coverage. The VST Take UI/processor still calls the captured-Lead path; arrangement export is not yet exposed in the UI. | Run current CI; connect a real arrangement planner to `startArrangement()` and expose a separate VST UI action; verify track identity, timing, expression and playback in a DAW. |
| HMS-REQ-069 | `src/dsp/MaqamInterpreter.*`, `src/vst3/HmsProcessor.*` | Maqam/tonic controls and interpreter foundations exist; full pre-performance context constraints and accuracy need tests. | Preselect tempo/maqam/tonic fixtures and raw-versus-interpreted preservation tests. |
| HMS-REQ-070 | `src/core/PerformanceQuantizer.*`, `tests/performance_quantizer_test.cpp` | Quantizer foundation and tests exist; preservation of expressive groove across real performances is not yet accepted. | Add swing/rubato/ornament annotated fixtures and comparative preservation metrics. |
| HMS-REQ-071 | `src/bridge/VirtualMidiOutput.*`, `src/bridge/VirtualMidiWorker.*`, VST3 event output | MIDI output/virtual endpoint foundation exists; real DAW keyboard-like reception is not host-verified. | End-to-end Cubase AI 16, FL Studio and Ableton Live Lite tests, including note-off/recovery. |
| HMS-REQ-072–073 | Core event model, instrument profiles, host adapter registry | Architecture intent exists; universal extension and separate mixed-audio/source-separation capabilities remain planned. | Contract tests and independent capability benchmarks; never infer polyphonic/mixed-source support from monophonic tracking. |

### First experimental release evidence boundary
- Ubuntu job in CI run `51676130291` completed build, native tests, VSTGUI descriptor validation, offline pitch tests and VST3 bundle upload successfully for commit `705acd9319c36c3c9ee5ed7e9f1fa69928948b8d`.
- The Windows job for that run was cancelled after subsequent documentation commits triggered newer workflow activity; it is not a Windows pass.
- CI evidence does not establish that the plugin editor opens in the user's DAW, that a DAW receives MIDI, or that instrument-specific recognition works.
- The first test build is limited to the implemented live monophonic voice-to-MIDI path and only those capture/export/route functions that pass current CI and later host tests.


### Multi-track arrangement export implementation note (2026-12-25)
- `PerformanceTakeMidiExporter::encodeArrangement()` now accepts completed `ArrangementTrack` lanes, projects them through `MultiTrackMidiProjector`, and encodes one named SMF Type 1 track per lane plus the tempo map.
- Regression coverage now constructs independent Lead, Bass and Percussion lanes and checks the resulting track count, note count and track names.
- `PerformanceTakeMidiExportWorker::startArrangement()` now runs the multi-lane encode and atomic file write off the UI/audio callback and is covered by the worker test.
- The VST processor/UI still invokes only the captured-Take Lead exporter. No arrangement planner is currently connected to the new worker API, and no full-arrangement export button exists yet.
- First experimental Take export therefore remains Lead-only until the planner, UI action and real-host test are completed.


### Tempo-derived percussion groove generator (2026-12-25)
- `MultiInstrumentArrangementEngine::buildRhythmPattern()` now creates deterministic tempo-based patterns for Maqsum 4/4, Saidi 4/4, Malfuf 2/4, Wahda 4/4 and Straight Pop 4/4.
- Groove steps are generated independently of lead note timing/pitches, with configurable MIDI note maps so Arabic percussion libraries are not forced into one GM mapping.
- Regression tests cover tempo-derived offsets, bar repetition, preset event counts, custom Arabic note mapping, invalid tempo rejection, and rendering the resulting pattern into a percussion lane.
- These are foundational programmed grooves, not learned or human-reviewed performance models; musical feel, regional variants, swing and articulation remain future validation work.
