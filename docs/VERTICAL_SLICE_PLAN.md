# HMS — First Vertical Slice Implementation Plan

**Slice:** Offline Monophonic Voice-to-MIDI  
**Plan version:** 0.1  
**Status:** Proposed execution baseline; production slice not started. Isolated synthetic YIN/WAV experiments exist and are explicitly not production implementation.  
**Target:** A reproducible offline pipeline that imports a documented WAV input, estimates continuous monophonic pitch with uncertainty, infers editable note events, stores them in UMEM, exports MIDI, and emits an evaluation report.

## 1. Scope boundary

### Included
- WAV PCM import for the initial controlled format set.
- Mono analysis path; initial supported input is mono PCM16 WAV. Stereo inputs are rejected in the first adapter; any later downmix policy requires separate tests.
- Source metadata and content hash.
- Replaceable F0 estimator interface.
- Independently authored YIN-family baseline experiment.
- Voicing/confidence and raw pitch trajectory.
- First-pass note-event segmentation.
- UMEM v0.2 minimum event model.
- Standard MIDI 1.0 note-on/note-off export with explicit nearest-key projection report.
- Synthetic test fixtures, deterministic tests, and analysis report.

### Excluded
- Live microphone capture and live MIDI.
- VST3/DAW plugin, UI, and FL Studio integration.
- Polyphony, source separation, harmony assignment.
- Automatic maqam recognition or pitch snapping.
- MPE/pitch-bend export.
- Drawing-to-Music.
- Denoising unless a measured experiment proves it improves the baseline without harming pitch evidence.

## 2. Pipeline

WAV file → decoder/input adapter → normalized mono sample buffer → frame scheduler → F0 estimator → voiced/pitch observations → note-event inference → UMEM document → MIDI projection + loss report → evaluation report.

Every stage receives explicit units, source-time mapping, configuration, and error semantics. No stage may silently quantize continuous pitch.

## 3. Proposed module boundaries

| Module | Responsibility | Initial interface/output |
|---|---|---|
| HMS-01 Audio Source | Validate WAV metadata and source identity | AudioSource + source hash |
| HMS-02 Audio Decode | Decode supported PCM samples | SampleBuffer + sample rate |
| HMS-03 Frame Scheduler | Produce deterministic analysis frames | FrameView with sample/time bounds |
| HMS-04 F0 Estimator | Estimate F0, voicing, periodicity/confidence | PitchObservation sequence |
| HMS-05 Pitch Postprocess | Reject invalid values and preserve raw trajectory | Validated observations + diagnostics |
| HMS-06 Event Inference | Infer monophonic note boundaries and continuity | Note hypotheses + confidence |
| HMS-07 UMEM Core | Validate committed notes, curves, provenance, time | UMEM document |
| HMS-08 MIDI Projection | Convert events to MIDI 1.0 with loss report | MIDI file + projection report |
| HMS-09 Evaluation | Compare against fixtures/annotations | Metrics and run manifest |
| HMS-10 CLI | Reproducible command-line orchestration | Exit code + report paths |

These are logical boundaries, not a requirement to create ten separate libraries or processes.

## 4. Initial technical defaults (subject to spike)
- Language: C++17.
- Build: CMake.
- First supported development target: Windows x64; add Linux CI where available.
- Input: PCM WAV only for the first slice; reject unsupported encodings explicitly.
- Analysis: deterministic offline processing.
- Estimator: independent YIN-family baseline behind an interface; window/hop are configuration, not hard-coded product truths.
- Evaluation comparators: librosa pYIN and CREPE run separately, not linked into the native executable.
- MIDI: SMF Type 1 or Type 0 choice to be made with exporter tests; initial single lead track may use Type 0.
- Serialization: UMEM JSON only after the schema validator and contract tests are defined.

## 5. Task sequence and evidence

### VS-00 — Toolchain spike  
**Requirement links:** HMS-REQ-050, HMS-REQ-054, HMS-REQ-055
- Establish compiler version, CMake version, CI runner, warning policy.
- Build a trivial C++17 executable and unit-test target.
- Evidence: CI run URL, compiler/build logs, platform matrix.

### VS-01 — Audio fixture and WAV reader  
**Requirement links:** HMS-REQ-001, HMS-REQ-002, HMS-REQ-054

**Current experiment evidence:** deterministic synthetic fixtures and a strict mono PCM16 WAV reader/CLI exist and pass synthetic CI. The production audio-source adapter and broader supported-format policy remain pending.
- Add deterministic generated WAV fixtures (tones, harmonics, silence, slides, vibrato, noise).
- Implement strict WAV header/format validation and sample conversion.
- Evidence: fixture hashes, parser tests, malformed-file tests.

### VS-02 — UMEM contract core  
**Requirement links:** HMS-REQ-010, HMS-REQ-050, HMS-REQ-051, HMS-REQ-052
- Implement time/pitch primitives and note/curve/provenance structures.
- Implement validation and versioned JSON serialization only after schema is reviewed.
- Evidence: unit tests, round-trip tests, invalid-value rejection.

### VS-03 — F0 estimator baseline  
**Requirement links:** HMS-REQ-003, HMS-REQ-005

**Current experiment evidence:** isolated YIN baseline produces synthetic frame-level pitch and trajectory JSON. A separate Python gap-based segmenter creates uncommitted note hypotheses for separated notes and preserves glide/vibrato curves; legato note splitting and precise boundaries remain unsolved. An exploratory pYIN 0.11.0 comparison is documented; repeat on current 1.0.1 and human-humming fixtures, and compare CREPE, before estimator selection.
- Implement YIN-family estimator independently from published algorithm description.
- Keep raw candidate/periodicity diagnostics; do not claim confidence calibration.
- Evidence: synthetic frequency sweep, octave-error report, benchmark comparison.

### VS-04 — Note inference  
**Requirement links:** HMS-REQ-004, HMS-REQ-006, HMS-REQ-007

**Current experiment evidence:** isolated gap-based Python segmenter passes synthetic two-note, glide, vibrato, and silence tests. It does not yet solve legato note splitting or precise onset/offset boundaries.
- Add hysteresis/continuity logic and explicit gap/transition handling.
- Preserve uncertainty and candidate-to-committed mapping in analysis report.
- Evidence: event boundary tests, fragmentation/merging metrics.

### VS-05 — MIDI projection  
**Requirement links:** HMS-REQ-020, HMS-REQ-021, HMS-REQ-022

**Current experiment evidence:** a separate Python MIDI 1.0 Type 0 projection from note hypotheses passes Windows/Ubuntu CI with nearest-key loss reporting and independent parse-back checks. It is not the production UMEM exporter and has not been tested in FL Studio.
- Write note-on/off and tempo metadata.
- Produce pitch-approximation error report; do not mutate UMEM.
- Evidence: parse-back tests and independent MIDI inspection.

### VS-06 — End-to-end evaluation  
**Requirement links:** HMS-REQ-003, HMS-REQ-004, HMS-REQ-005, HMS-REQ-006, HMS-REQ-020, HMS-REQ-051, HMS-REQ-052, HMS-REQ-055
- Run all synthetic fixtures and approved consented recordings.
- Compare YIN baseline with pYIN/CREPE where environment permits.
- Evidence: versioned manifest, metrics by stratum, failure catalog, reproducible run record.

## 6. Acceptance criteria

The slice is not accepted merely because it compiles. Acceptance requires:
1. Valid and invalid WAV inputs handled deterministically.
2. Silence/unvoiced regions represented as such, not fabricated notes.
3. Continuous pitch and source timing preserved through UMEM.
4. Note segmentation evaluated against reviewed annotations.
5. MIDI export parses correctly and reports pitch projection loss.
6. Repeated runs on the same inputs/configuration are deterministic within declared numeric tolerances.
7. Failures and unsupported inputs are documented.
8. FL Studio import/playback is tested before any host-compatibility claim.

Numeric accuracy thresholds are to be set after the pilot corpus and estimator baseline exist, as described in EVALUATION_PLAN.md.

## 7. Risks and controls
- **Octave errors:** report separately; include harmonic-rich and weak-fundamental fixtures.
- **Breathy/weak humming:** preserve unvoiced/low-confidence frames; do not force notes.
- **Vibrato/slides:** retain pitch curves; event segmentation must not erase expressive movement.
- **Maqam/microtones:** do not snap to 12-TET in the analysis core; MIDI 1.0 projection loss is explicit.
- **License creep:** no new dependency enters the build without versioned provenance and license review.
- **Premature plugin coupling:** no DAW SDK in the core dependency graph.

## 8. Preconditions before production implementation
- UMEM semantics accepted and frozen by ADR.
- C++17/CMake toolchain spike passes.
- WAV fixture generator and test strategy approved.
- First dependency shortlist reviewed; initial baseline can remain dependency-free.
