# HMS — Product Requirements & Acceptance Baseline

**Version:** 0.1  
**Status:** Draft requirements baseline for Stage 0 review; thresholds remain to be measured and approved.

## 1. Requirement conventions
- IDs are stable references for architecture, tests, and roadmap traceability.
- Priority: **P0** foundational/first usable slice; **P1** core capability after baseline; **P2** advanced/future capability.
- Draft items remain subject to refinement.
- No requirement is satisfied without recorded evidence.

## 2. Product requirements

### Voice input and analysis
| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-001 | P0 | Accept a documented audio source for offline analysis. | Supported-format/device matrix and reproducible import/capture test. |
| HMS-REQ-002 | P0 | Retain source identity and capture/import metadata. | Output report identifies source, sample rate, channels, and processing configuration. |
| HMS-REQ-003 | P0 | Emit time-referenced pitch estimates with confidence/validity. | Unit and annotated-recording tests, including silence and unvoiced intervals. |
| HMS-REQ-004 | P0 | Infer monophonic note events from humming in the first transcription slice. | Note-level and timing evaluation on an annotated corpus. |
| HMS-REQ-005 | P1 | Preserve pitch movement within a note. | Trajectory comparison on slides and vibrato fixtures. |
| HMS-REQ-006 | P1 | Estimate onset, offset, and duration independently of pitch quantization. | Boundary evaluation on legato and detached examples. |
| HMS-REQ-007 | P1 | Estimate expressive features such as vibrato, dynamics, and articulation when supported by evidence. | Feature-specific benchmark and uncertainty reporting. |
| HMS-REQ-008 | P2 | Support polyphonic transcription and vocal-harmony/voice assignment. | Multi-pitch benchmark with declared supported scenarios and limitations. |

### Musical and maqam intelligence
| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-010 | P0 | Preserve raw pitch observations separately from interpreted musical pitch. | Tests prove interpretation does not overwrite source estimates. |
| HMS-REQ-011 | P1 | Represent maqam and tonic context explicitly. | Curated maqam/tonic fixtures with reviewed expected interpretation. |
| HMS-REQ-012 | P1 | Preserve quarter-tone and finer pitch distinctions internally. | Round-trip tests across internal model and supported output encodings. |
| HMS-REQ-013 | P1 | Expose Strict, Expressive, and Raw interpretation policies with documented behavior. | Same fixtures processed under each policy with explainable differences. |
| HMS-REQ-014 | P2 | Represent modulation and ambiguous/uncertain maqam interpretations. | Reviewed transition/ambiguity corpus and confidence behavior. |

### MIDI and DAW workflow
| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-020 | P0 | Export editable MIDI from the first offline slice. | Export parses correctly and preserves expected event timing and pitch approximation. |
| HMS-REQ-021 | P1 | Preserve supported pitch-expression data using a documented MIDI compatibility strategy. | MIDI inspection and playback tests in supported target configurations. |
| HMS-REQ-022 | P1 | Make FL Studio the first DAW workflow target. | Installation, import/playback, timing, and expression tests in a recorded FL Studio version. |
| HMS-REQ-023 | P2 | Allow additional DAW adapters without changing core musical inference. | Adapter contract and independent host test suites. |

### Live performance
| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-030 | P1 | Process live audio incrementally with bounded buffering. | Streaming tests and buffer/overload telemetry. |
| HMS-REQ-031 | P1 | Report measured end-to-end latency under stated conditions. | Reproducible latency distribution with hardware, device, sample rate, and buffer settings. |
| HMS-REQ-032 | P1 | Define behavior for overload, dropped blocks, and recovery. | Fault/overload injection and long-duration stability tests. |

### Drawing-to-Music
| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-040 | P1 | Map normalized X/Y gesture coordinates to declared musical time and pitch domains. | Deterministic geometry-to-event tests. |
| HMS-REQ-041 | P1 | Preserve gesture curves and optionally map gesture speed/shape to expression. | Reproducible curve fixtures and editable output review. |
| HMS-REQ-042 | P2 | Apply optional maqam/tonic context without destroying raw gesture data. | Raw-versus-interpreted gesture round-trip tests. |

### Cross-cutting requirements
| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-050 | P0 | Keep core musical data contracts independent of UI and a specific DAW SDK. | Build/dependency boundary review. |
| HMS-REQ-051 | P0 | Retain source/time provenance and algorithm/configuration identity for inferred events. | Traceability tests and exported analysis report. |
| HMS-REQ-052 | P0 | Represent uncertainty; do not label it calibrated probability without validation. | Schema review and calibration report where applicable. |
| HMS-REQ-053 | P0 | Separate live/offline performance policies while sharing domain semantics. | Architecture and integration tests. |
| HMS-REQ-054 | P0 | Review dependencies, models, datasets, and samples technically and legally before adoption. | Dependency register and approved decision record. |
| HMS-REQ-055 | P0 | Apply the evidence vocabulary in VERIFICATION.md to all status claims. | Release/PR evidence audit. |

## 3. Non-functional dimensions to quantify
Pitch accuracy, note-level quality, onset/offset error, live latency and tail latency, CPU/memory, long-session stability, device-change recovery, portability, reproducibility, and editing usability. Numeric targets must be set after baseline measurement and product decisions.

## 4. First release acceptance boundary
The first demonstrable slice is: **offline audio input → monophonic pitch estimates with confidence → note-event inference → UMEM → editable MIDI export → evaluation report.**

Live mode, polyphony, drawing, a complete maqam engine, and a finished plugin are not prerequisites for this first slice.

## 5. Traceability rule
Every implementation task references requirement IDs. Every acceptance test references the requirement it verifies. Requirements without tests are not complete; tests without a requirement or documented engineering rationale should be reviewed.
