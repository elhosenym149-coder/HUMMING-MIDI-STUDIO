# HUMMING MIDI STUDIO (HMS)

**AI-powered Humming-to-MIDI Studio with Arabic Maqam Intelligence**

HMS is an independent research and engineering project for converting human humming, vocal performance, and visual musical gestures into expressive, editable MIDI.

 > **Current status: Foundation, engineering research, and isolated synthetic pitch-analysis experiments.** The earlier C++17/CMake and WAV-to-pitch baseline passed CI on Windows and Ubuntu. Expanded evaluator, UMEM semantic/schema validation, and trajectory-provenance changes are committed but awaiting a fresh run; three recent Actions attempts ended before runner assignment, with no workflow steps executed. No production audio engine, real-humming accuracy, latency measurement, production MIDI export, or DAW verification is claimed.

## Project identity
- Repository: elhosenym149-coder/HUMMING-MIDI-STUDIO
- Default branch: main
- Independent codebase, architecture, dependency graph, tests, releases, and roadmap.
- MAQAM MIDI AI (MAI) is a separate research reference only. HMS is not its fork or branch, and no code or dependencies transfer automatically.

## Product vision
Convert humming and drawn musical gestures into expressive MIDI while preserving pitch movement, rhythm, articulation, and Arabic maqam/microtonal intent.

## Core capability areas
1. Voice-to-MIDI: monophonic first, then polyphonic and vocal harmony; pitch, confidence, onset/offset, duration, vibrato, pitch bend, velocity, and noise handling.
2. Live humming performance and low-latency MIDI.
3. Maqam and musical intelligence: maqam, tonic, quarter-tones/microtones, Strict / Expressive / Raw interpretation.
4. Drawing-to-Music: points, lines, curves, and gestures mapped to time, pitch, and expression.
5. Instrument-aware performance mapping.
6. DAW integration, FL Studio first.

## Engineering rules
- Separate inspected facts, reported history, hypotheses, proposals, implementation, and verification.
- Never call a feature implemented, tested, or verified without direct evidence.
- Review technology, model, dataset, and license before adoption.
- Keep capture, analysis, interpretation, event representation, and output separable.
- No cross-project code or dependency transfer without explicit review and approval.

## Documentation
- [Project Charter](docs/PROJECT_CHARTER.md)
- [Product Requirements](docs/REQUIREMENTS.md)
- [Requirements Traceability](docs/TRACEABILITY_MATRIX.md)
- [System Architecture](docs/ARCHITECTURE.md)
- [Module Map](docs/MODULE_MAP.md)
- [Data Flow](docs/DATA_FLOW.md)
- [UMEM v0 Proposal](docs/UMEM_SPEC.md)
- [UMEM v0.2 Contract Decisions](docs/UMEM_CONTRACT_DECISIONS.md)
- [UMEM Draft Schema](docs/UMEM_SCHEMA_DRAFT.md)
- [Schema Validator Dependency Review](docs/SCHEMA_VALIDATOR_DEPENDENCIES.md)
- [Engineering Loop Report — 2026-11-28](docs/ENGINEERING_LOOP_2026-11-28.md)
- [Technology Assessment](docs/TECHNOLOGY_ASSESSMENT.md)
- [Evaluation Plan](docs/EVALUATION_PLAN.md)
- [First Vertical Slice Plan](docs/VERTICAL_SLICE_PLAN.md)
- [C++17 Toolchain Spike](docs/TOOLCHAIN_SPIKE.md)
- [Synthetic Audio Fixtures](docs/SYNTHETIC_FIXTURES.md)
- [Experimental YIN Baseline](docs/YIN_BASELINE_EXPERIMENT.md)
- [Exploratory pYIN Comparison](docs/PYIN_EXPLORATORY_COMPARISON.md)
- [Pitch Comparator Research](docs/COMPARATOR_RESEARCH_2026-11-28.md)
- [Human Humming Pilot Protocol](docs/HUMAN_HUMMING_PILOT_PROTOCOL.md)
- [Note Hypothesis Experiment](docs/NOTE_HYPOTHESIS_EXPERIMENT.md)
- [MIDI Projection Experiment](docs/MIDI_PROJECTION_EXPERIMENT.md)
- [Experimental Pipeline Report](docs/EXPERIMENTAL_PIPELINE_REPORT.md)
- [Roadmap](docs/ROADMAP.md)
- [Stage 0 Exit Review](docs/STAGE_0_EXIT_REVIEW.md)
- [Prototype Inventory](docs/PROTOTYPE_INVENTORY.md)
- [Decision Log](docs/DECISION_LOG.md)
- [Research Register](docs/RESEARCH_REGISTER.md)
- [Verification and QA](docs/VERIFICATION.md)
- [Contribution Rules](CONTRIBUTING.md)

## Evidence boundary
A previously supplied prototype archive was inspected as a reference. It reportedly contains a JUCE/C++ prototype with YIN-style monophonic pitch tracking, basic MIDI output, a small fixed maqam set, interpretation modes, and pitch-bend configuration. Its documentation indicated build and DAW testing had not yet occurred. It is not accepted as the production architecture and its capabilities are not considered verified.

This repository starts as a clean foundation. No MAI source code is included.
