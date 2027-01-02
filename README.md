# HUMMING MIDI STUDIO (HMS)

**AI-powered Humming-to-MIDI Studio with Arabic Maqam Intelligence**

HMS is an independent research and engineering project for converting human humming, vocal performance, and visual musical gestures into expressive, editable MIDI.

 > **Current status: Draft PR #14 contains the limited live VST3 slice. CI status is commit-specific; consult the latest workflow run before treating either platform as verified.** Both platforms pass the Steinberg VST3 Validator (47/47) and all six native tests. The plugin accepts mono voice audio, passes the audio through unchanged, and emits live MIDI notes plus continuous pitch bend for glides and quarter tones. It includes eight maqam choices, tonic selection, Raw / Expressive / Strict interpretation, gate, pitch-bend range, MIDI channel, velocity, note stability, bypass, a Windows VSTGUI editor, and saved controller/processor state. FL Studio discovery/routing, real-humming accuracy, and measured end-to-end latency remain unverified. A read-only VST3 metadata scanner discovers public bundle descriptors without loading plug-in binaries; it does not inspect presets or Kontakt library internals.

## Build the native VST3

The default CMake build now includes the VST3 plug-in and fetches the pinned Steinberg VST3 SDK on first configure (internet is required once).

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel

To build only the non-plugin research/tests without downloading the VST3 SDK:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DHMS_BUILD_VST3=OFF

The current live plug-in target is hms_voice_to_midi.vst3. It accepts mono audio, preserves it at the output, and emits MIDI note events plus pitch bend. Maqam, tonic, interpretation, gate threshold, pitch-bend range, MIDI channel, velocity, note stability, and MIDI bypass are exposed as VST3 parameters. The receiving instrument must honor MIDI RPN 0 / pitch bend for microtonal output. A first-pass Performance Input and Target Instrument selector (44 instrument/role entries with pictograms) is now present as a saved VST parameter/UI scaffold; it is not yet connected to instrument-aware DSP or arrangement scanning. Windows build: [Open latest VST3 workflow and download the Windows artifact](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/workflows/vst3-build.yml). Linux build: [Open latest VST3 workflow and download the Linux artifact](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/workflows/vst3-build.yml). These are CI artifacts, not a tagged production release.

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
6. Universal MIDI composition and transformation: maqam-aware chords, independent harmony lines, bass/rhythm roles, controlled variations and non-destructive MIDI adaptation.
7. Local musical knowledge packs and a license-aware MIDI pattern library.
8. DAW integration, FL Studio first.

## Engineering rules
- Separate inspected facts, reported history, hypotheses, proposals, implementation, and verification.
- Never call a feature implemented, tested, or verified without direct evidence.
- Review technology, model, dataset, and license before adoption.
- Keep capture, analysis, interpretation, event representation, and output separable.
- No cross-project code or dependency transfer without explicit review and approval.

## Documentation
 - [Offline Pitch-to-Hypothesis Pipeline](docs/OFFLINE_PITCH_TO_HYPOTHESES_PIPELINE.md)
- [UI Design System](docs/UI_DESIGN_SYSTEM.md)
- [Product UI Design Specification](docs/UI_PRODUCT_DESIGN_SPEC.md)
- [DAW & Plug-in Interoperability](docs/DAW_PLUGIN_INTEROPERABILITY.md)
- [Host Adapter Registry](config/integrations/host_adapter_registry.json)
- [VST3 Library Scanner](docs/VST3_LIBRARY_SCANNER.md)
- [VST3 scanner implementation](tools/vst3_library_scanner.py)
- [Windows VST3 Installation](docs/INSTALL_WINDOWS_VST3.md)
- [Windows Virtual MIDI Keyboard Routing](docs/host-guides/Virtual-MIDI-Keyboard.txt)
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
- [ML Model Inventory & Integration](docs/ML_MODEL_INVENTORY_AND_INTEGRATION.md)
- [Machine-Readable ML Model Registry](config/ml/model_registry.json)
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
- [Intelligent Performer VST specification](docs/VST_INTELLIGENT_PERFORMER_SPEC.md)
- [Universal MIDI Composer & Transformer Engine](docs/UNIVERSAL_MIDI_COMPOSER_ENGINE_SPEC.md)
- [Knowledge Pack Manifest v1](docs/KNOWLEDGE_PACK_FORMAT.md)
- [Knowledge Pack JSON Schema](schemas/knowledge-pack/knowledge-pack-manifest.schema.json)
- [Knowledge Pack validator](tools/validate_knowledge_pack.py)
- [MIDI Knowledge Library Indexer](docs/MIDI_KNOWLEDGE_LIBRARY_INDEXER.md)
- [MIDI Knowledge Indexer tool](tools/midi_knowledge_indexer.py)
- [Independent Counter-Melody Generator](docs/COUNTER_MELODY_GENERATOR.md)
- [Counter-Melody Generator C++ header](src/core/CounterMelodyGenerator.h)
- [Harmony Progression Generator](docs/HARMONY_PROGRESSION_GENERATOR.md)
- [Harmony Progression Generator C++ header](src/core/HarmonyProgressionGenerator.h)
- [Maqam MIDI Transformer](docs/MAQAM_MIDI_TRANSFORMER.md)
- [Maqam MIDI Transformer C++ header](src/core/MaqamMidiTransformer.h)
- [Locked Composition Variation Engine](docs/LOCKED_COMPOSITION_VARIATION_ENGINE.md)
- [Variation Engine C++ header](src/core/CompositionVariationEngine.h)
- [Universal MIDI Composition Pipeline](docs/UNIVERSAL_MIDI_COMPOSITION_PIPELINE.md)
- [Composition Pipeline C++ header](src/core/UniversalMidiCompositionPipeline.h)
- [Standard MIDI File Reader](docs/STANDARD_MIDI_FILE_READER.md)
- [Standard MIDI File Reader C++ header](src/core/StandardMidiFileReader.h)
- [MIDI Import Composition Workflow](docs/MIDI_IMPORT_COMPOSITION_WORKFLOW.md)
- [MIDI Import Composition C++ header](src/core/MidiImportCompositionWorkflow.h)
- [Local MIDI Pattern Retrieval](docs/LOCAL_MIDI_PATTERN_RETRIEVAL.md)
- [MIDI Knowledge Retriever CLI](tools/midi_knowledge_retriever.py)
- [Knowledge Library → Composer workflow](docs/HMS_KNOWLEDGE_LIBRARY_COMPOSE_WORKFLOW.md)
- [Knowledge Library composer runner](tools/hms_knowledge_library_compose.py)
- [HMS MIDI Composer CLI](docs/HMS_MIDI_COMPOSER_CLI.md)
- [Composer CLI source](src/tools/hms_midi_compose.cpp)
- [Instrument icon and profile catalog](docs/INSTRUMENT_ICON_CATALOG.md)
- [FL Studio bridge and Piano Roll integration](integrations/fl_studio/README.md)
- [Machine-readable instrument profile templates](config/instruments/instrument_profiles.json)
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


## Intelligent Performer VST specification

The expanded product/build specification is maintained in [docs/VST_INTELLIGENT_PERFORMER_SPEC.md](docs/VST_INTELLIGENT_PERFORMER_SPEC.md). It defines humming, singing, instrument imitation, percussion, maqam locking, instrument-aware reconstruction, candidate interpretations, DAW routing, library inspection, and phased acceptance gates. The specification is a target, not a claim that these capabilities are already implemented.


## Universal instrument scope and first experimental release

HMS's long-term target is support for **all musical instruments and instrument traditions worldwide**, including regional/traditional, orchestral, plucked, bowed, wind, brass, percussion, keyboard, electronic, sampled, hybrid and user-defined instruments. The instrument registry is extensible and has no fixed 44-instrument ceiling. Recognition, transcription, articulation, expression, arrangement and playback are separate capabilities; each must have its own evidence.

The first experimental VST3 build is intentionally narrower: live monophonic audio-to-MIDI with maqam/tonic interpretation and pitch-bend output, plus only those capture/take/export/routing workflows that pass the current build and host tests. The 44 initial selector entries are UI/profile scaffolding, not 44 completed instrument engines. Current take export is lead-only; the offline arrangement engine is an early foundation, not a verified universal multi-track arranger.

The Universal MIDI Composer specification defines the local knowledge-pack adapter, free/user MIDI library indexing, maqam/tonic/melody/register constraints, chord and independent harmony-line generation, seeded variations, and non-destructive MIDI transformation. It is a target contract; only the capabilities separately marked implemented and verified are part of a usable build.

See [Universal instrument requirements](docs/REQUIREMENTS.md), [active staged roadmap](docs/ROADMAP.md), [project charter](docs/PROJECT_CHARTER.md), [instrument catalog](docs/INSTRUMENT_ICON_CATALOG.md), and [requirements traceability](docs/TRACEABILITY_MATRIX.md). Never treat CI success alone as real-DAW or instrument-recognition verification.
