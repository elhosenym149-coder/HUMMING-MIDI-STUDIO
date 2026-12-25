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

**Current microtonal MIDI constraint (experimental core support):** explicit harmony tones may carry cents offsets. Static offsets are represented by channel pitch-bend at note onset and reset after the final overlapping note sharing that bend. Standard MIDI 1.0 pitch bend is channel-wide; simultaneous notes on one channel that require different bend values are rejected. Instruments without pitch-bend support reject microtonal note output. Independent bends per simultaneous note require a future MPE or multi-channel allocator and must not be claimed as complete.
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


## Universal instrument and performance requirements (2026-12-25)

The product target is **all musical instruments and instrument traditions worldwide**, including future/custom instruments. This is a long-term requirement; it does not mean every instrument is implemented in the first experimental release.

| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-060 | P1 | Maintain an extensible global instrument taxonomy covering acoustic, electric, electronic, sampled, synthesized, regional, folk, orchestral, contemporary and hybrid instruments. | Versioned registry, aliases/localized names, family coverage review, extension tests; no closed 44-item limit. |
| HMS-REQ-061 | P1 | Support user-defined instrument profiles where no reviewed built-in profile exists. | Import/export schema, validation, conflict handling and round-trip tests. |
| HMS-REQ-062 | P1 | Track support independently for detection, pitch/event transcription, polyphony, register, articulation, expression, MIDI mapping, arrangement and playback. | Per-capability status and evidence in each profile; unsupported capabilities surfaced to users. |
| HMS-REQ-063 | P1 | Reconstruct instrument performance from recorded audio or imitation, preserving timing, pitch movement, dynamics and observable techniques without inventing unobserved details. | Family-specific annotated corpus, technique precision/recall and uncertainty report. |
| HMS-REQ-064 | P1 | Model instrument-specific articulation and technique vocabularies, including transitions and simultaneous techniques where applicable. | Profile-specific fixtures and MIDI round-trip/playback tests. |
| HMS-REQ-065 | P1 | Support monophonic and polyphonic instruments according to explicit, benchmarked profile capabilities. | Declared polyphony limits and family-specific multi-pitch benchmarks. |
| HMS-REQ-066 | P1 | Preserve instrument tuning systems, transposition, register, playable range and microtonal behavior. | Reviewed tuning/range fixtures and output compatibility tests. |
| HMS-REQ-067 | P1 | Provide distinct performance models for every generated arrangement role/instrument; do not merely copy the lead line to all tracks. | Independent melody/bass/harmony/rhythm/percussion tests and musical review. |
| HMS-REQ-068 | P1 | Export editable multi-track MIDI with named instrument/role tracks and supported expression data. | SMF Type 1 parser tests, track identity/timing/expression checks and DAW playback. |
| HMS-REQ-069 | P1 | Allow tempo and maqam/tonic to be selected before live performance; interpretation/correction must honor those choices while preserving raw input. | Preselected-context tests across maqams, quarter tones, ambiguous notes and raw-versus-corrected comparisons. |
| HMS-REQ-070 | P1 | Provide expressive, performance-aware quantization that can stabilize timing without flattening intentional groove, swing, rubato, ornament or articulation. | Comparative fixtures, deviation-preservation metrics and user A/B review. |
| HMS-REQ-071 | P1 | Deliver live MIDI to a DAW as keyboard-like MIDI input where the host/route supports it, including safe note-off, sustain and recovery behavior. | End-to-end tests in each named DAW with exact route, instrument, logs and recorded playback. |
| HMS-REQ-072 | P1 | Support instrument and role expansion without redesigning the core event model or coupling the engine to one DAW. | Contract tests, adapter tests and profile plug-in/registry extension tests. |
| HMS-REQ-073 | P1 | Distinguish instrument imitation, isolated instrument transcription, mixed/polyphonic audio recognition and source separation; never infer one capability from another. | Separate acceptance suites and explicit user-facing capability declarations. |

### First experimental release boundary

The first user-test build is a deliberately limited vertical slice, not the universal-instrument release. Its scope is the currently implemented live monophonic audio-to-MIDI path, maqam/tonic and interpretation controls, pitch bend, capture/take workflow and whichever export/routing functions pass current platform CI and subsequent host tests. The 44 selector/profile entries are a starter taxonomy/UI foundation only. They do not establish 44 working instrument engines. The current take MIDI exporter is lead-only; the arrangement engine is an offline early foundation and is not yet a verified multi-track live arranger.

Release acceptance must identify each item as **Implemented**, **CI-verified**, **Host-verified**, **Experimental**, **Planned** or **Not supported**. A CI pass alone does not establish DAW routing, instrument recognition, real-world transcription accuracy or universal instrument support.



## Universal composition, knowledge and MIDI transformation requirements

| ID | Priority | Requirement | Acceptance evidence |
|---|---|---|---|
| HMS-REQ-080 | P1 | Extend the existing HMS arrangement/performance/MIDI pipeline into one reusable composer engine; do not create a duplicate MIDI writer or parallel arrangement core. | Architecture trace and integration tests showing the existing event, arrangement and MIDI projection path is reused. |
| HMS-REQ-081 | P1 | Load versioned, provenance-preserving Knowledge Packs derived selectively from `maqam-stream-ai` without a mandatory runtime/network dependency on that repository. | Pack schema/version tests, source-commit manifest, deterministic local import, unknown-field preservation and offline retrieval test. |
| HMS-REQ-082 | P1 | Import licensed free MIDI collections and user-selected MIDI folders into a local content-indexed knowledge library. | Hash/provenance/license records, content-based indexing, corrupt-file and duplicate tests, original-file immutability. |
| HMS-REQ-083 | P1 | Analyze source melody/MIDI for maqam, tonic, tuning, register, phrase, rhythm and confidence, while preserving raw observations and alternatives. | Reviewed maqam fixtures, ambiguous cases, raw/interpreted round trips and confidence/evidence reports. |
| HMS-REQ-084 | P1 | Generate maqam-aware chord candidates, playable voicings/inversions and progressions compatible with a selected melody. | Harmony/voice-leading tests, instrument-range tests and reviewed musical examples. |
| HMS-REQ-085 | P1 | Generate an independent harmony/counter-melody line with its own contour, rhythm and register; do not merely duplicate the lead or relabel chord tones. | Counter-line independence, consonance/tension policy, phrase and register tests plus musical review. |
| HMS-REQ-086 | P1 | Generate bass, percussion, pad, arpeggio and other arrangement roles independently using role- and instrument-specific behavior. | Role-specific tests proving lanes are not simple copies of the lead; profile-specific fixtures. |
| HMS-REQ-087 | P1 | Provide deterministic Regenerate/Variation with a seed, candidate history, A/B comparison and per-dimension locks. | Fixed-seed reproducibility and distinct-candidate tests; locked melody/maqam/tonic/register/tempo constraints remain unchanged. |
| HMS-REQ-088 | P1 | Transform imported MIDI to a selected maqam/tonic, target melody, register, style or instrument profile without destroying the source. | MIDI parse-transform-export-parse tests, event diff, non-destructive source preservation and explicit conflict reporting. |
| HMS-REQ-089 | P1 | Allow users to choose maqam/tonic and register before composition; support Auto Detect and user-locked constraints. | Tests across reviewed maqam/tuning fixtures, register boundaries and locked-versus-auto behavior. |
| HMS-REQ-090 | P1 | Make each generated track editable and role/instrument identified, with supported expression and microtonal data. | Type 1 multi-track parser tests, track identity/timing/expression checks and DAW playback evidence. |
| HMS-REQ-091 | P1 | Keep detected/source events separate from generated accompaniment and transformed proposals. | UI/data-model tests and provenance inspection showing source/generated/edited origin. |
| HMS-REQ-092 | P1 | Preserve source MIDI and user edits; preview diffs and require explicit confirmation before replacement or DAW writes. | Immutable-source tests, undo/restore tests and host project diff showing no unrelated changes. |
| HMS-REQ-093 | P1 | Support an open-ended instrument taxonomy through profile-driven role engines, with per-capability evidence rather than a universal unsupported claim. | Profile extension tests and independent capability status/evaluation for each supported instrument family. |
| HMS-REQ-094 | P1 | Every imported MIDI/knowledge record must retain source, license, version, confidence and review status; unclear-rights material is quarantined. | License/provenance validation tests and auditable library records. |



### Microtonal MIDI compatibility constraints (current core foundation)

Explicit harmony tones may carry cents offsets. For MIDI 1.0 output, the projector uses channel-wide pitch bend and must send Registered Parameter Number 0,0 (pitch-bend sensitivity) before any bend-dependent note so the receiver uses the same semitone range as the projector. Bend reset must wait until the final overlapping note using that bend ends. A dynamic pitch frame is rejected when more than one note is active on the same channel. Simultaneous notes requiring incompatible static bends are rejected. Profiles without pitch-bend support reject microtonal notes and do not receive bend-range RPN setup. Independent simultaneous bends require a future MPE or multi-channel allocator.


### Independent-note MIDI channel allocation / future MPE

The current MIDI 1.0 projector is channel-wide and must reject overlapping notes when their bend requirements conflict. A future MPE-capable path must be a separate, explicitly selected projection mode until verified. Its acceptance contract includes: a declared MPE zone and member-channel count; RPN 6 zone configuration; RPN 0,0 bend sensitivity on each member channel; one active note per member channel; per-note note-on/off and bend routing; bend reset before channel reuse; deterministic allocation and explicit channel-exhaustion failure; and tests for simultaneous distinct bends, same-time note starts/ends, channel reuse, and malformed/ambiguous expression identity. Dynamic expression without a reliable note association must be rejected rather than assigned by guesswork.
