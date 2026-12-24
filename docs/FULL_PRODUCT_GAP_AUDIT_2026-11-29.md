# HMS Full Product Gap Audit — 2026-11-29

**Baseline inspected:** `main` plus draft PR #14 head `3447569e22d67840301581545bb0b7e332939e30`.
**Status:** Engineering audit; no claim of product completion.
**Product boundary:** HMS remains independent. No MAQAM AI, MAQAM-MIDI-AI-VST3, or DAW project code is imported.

## Verified repository state

- Mainline contains research prototypes, synthetic fixtures, draft UMEM contracts/validators, and experimental pitch/MIDI scripts.
- PR #14 adds a native VST3 live monophonic voice-to-MIDI slice, a Windows VSTGUI editor, maqam controls, pitch bend, and build packaging.
- PR #14 Windows and Ubuntu jobs both completed successfully on run 46268425556 and uploaded platform artifacts. This proves compilation/tests for that commit only; it does not prove complete product behavior or FL Studio compatibility.
- PR #14 remains draft and unmerged.
- The workflow currently builds and runs CTest; the 47/47 Steinberg Validator statement in the PR body refers to an earlier commit and must not be reused as evidence for the current head unless a validator run is recorded for this exact SHA.

## Full product capability audit

| Capability | Current evidence | Status / required work |
|---|---|---|
| Audio file import | Experimental WAV reader and fixture scripts | Not integrated as a user-facing offline workflow; define supported formats and robust errors |
| Microphone/device capture | VST3 mono input path | Host input path exists in plugin; device selection/standalone capture UX absent |
| Pitch tracking | Experimental YIN plus live tracker | Baseline exists; human-humming corpus and measured accuracy absent |
| Note/onset/offset inference | Python segmentation experiments | Not production-integrated; legato boundary and expressive event inference remain |
| Expressive features | Live pitch bend path | Vibrato, dynamics, articulation, ornaments not complete or benchmarked |
| Maqam/tonic | Eight-scale interpreter and plugin parameters | Initial implementation only; curated reviewed maqam behavior, modulation, ambiguity and tuning validation absent |
| UMEM | Draft schema, C++ experimental core | Contract not frozen/production-integrated across all paths |
| MIDI export | Experimental Python projection; live VST3 event output | No complete offline UMEM-to-SMF production exporter with verified expressive loss report |
| MIDI editor | None identified in production tree | Missing |
| Drawing-to-Music | Charter/requirements only | Missing gesture editor, mapping engine, preview and tests |
| Arrangement/parts generation | No integrated production engine identified | Missing |
| Instrument performance mapping | Architecture concept only | Missing instrument/genre articulation knowledge and mapping |
| Plugin UI/identity | VSTGUI XML plus SVG brand assets | First UI slice only; full product workflow and visual QA absent |
| DAW integration | VST3 event output and FL Studio instructions | FL Studio discovery/routing/recording/receiver test not performed |
| Installer/release | CI artifacts only | No tagged release, installer, compatibility matrix, or end-user setup validation |
| Evaluation/diagnostics | Synthetic tests and research tools | No reviewed consented humming corpus, end-to-end scorecard, latency/CPU/endurance evidence |

## Required integrated product workstreams

1. **Core domain and UMEM:** freeze versioned event, pitch-curve, timing, articulation, confidence, provenance and serialization contracts.
2. **Offline transcription:** audio import → preprocessing → pitch/voicing → temporal segmentation → expression analysis → UMEM → editable MIDI + loss/evaluation report.
3. **Maqam intelligence:** validated maqam/tonic/tuning model, raw-versus-interpreted separation, quarter-tone/continuous pitch, confidence and modulation.
4. **Live runtime:** bounded streaming, device/host lifecycle, overload recovery, note safety, measured latency and long-session stability.
5. **Drawing engine:** editable time/pitch curves, gesture-to-event mapping, maqam-aware interpretation and round-trip tests.
6. **Musical arrangement engine:** rhythm/tempo inference and editable melody, bass, harmony, drums and instrument-aware parts; generated parts must be represented in the same canonical event model.
7. **MIDI/editor workflow:** timeline/piano-roll/curve editing, undo/redo, quantization controls that never destroy source evidence, export and DAW handoff.
8. **VST3/standalone integration:** shared core, plugin host adapter, standalone capture/import, complete UI, Windows packaging.
9. **Quality/release:** annotated consented corpus, synthetic regression suite, independent MIDI parsing, Windows build, plugin validation, FL Studio host tests, installer smoke test and release manifest.

## Release gate — do not call HMS complete until all are true

- The core workflows above are implemented and connected in one product, not isolated experiments.
- Every requirement maps to an executable test or explicitly documented manual acceptance test.
- Offline humming and drawing both produce editable event/arrangement data.
- Maqam and expressive pitch survive internal processing and supported MIDI export with loss disclosed.
- Live VST3 and standalone workflows pass real host/device tests.
- FL Studio plugin discovery, MIDI routing, recording and playback are demonstrated.
- Windows package installs cleanly on a clean machine and includes version/license/dependency information.
- Accuracy, latency, CPU, memory, recovery and stability reports are published with test conditions.
- No feature is marked complete based only on compilation or UI presence.

## Execution order

Build the shared production core first, then complete offline humming-to-editable-MIDI, then drawing-to-MIDI and arrangement generation, then unify those paths with live VST3/standalone, then host QA and packaging. Keep the current VST3 slice as an adapter/prototype until it consumes the shared production core.


---

## Addendum — current implementation and universal scope (2026-12-25)

This audit's baseline is historical and must not be read as the current branch state. The VST3 work since the original audit has added a live monophonic audio-to-MIDI path, maqam/tonic controls, MIDI note/pitch-bend output, capture/take workflow, lead-only SMF export, a VSTGUI editor bridge, a Windows virtual MIDI bridge and an early offline role-based arrangement engine.

### Corrected current boundaries

| Area | Current state on the development branch | What is still not proven/implemented |
|---|---|---|
| Live audio-to-MIDI | Monophonic pitch tracking and MIDI note/pitch-bend output exist in the VST3 path. | Accuracy on real human humming/singing corpus, polyphonic recognition, broad instrument recognition and DAW end-to-end reception. |
| Maqam/tonic | Selector and interpretation foundations exist. | Full maqam-aware correction quality across all quarter tones/modulations and measured user recordings. |
| Capture and Takes | Worker-based capture, take list/refresh and export bridge exist in source. | Real host capture/export smoke test on the user's DAW and Windows package. |
| MIDI export | Lead-only SMF Type 1 export exists. | Multi-track take export with generated arrangement parts. |
| Arrangement | Early offline engine can render explicit harmony segments, bass roots, chordal/arpeggio roles and independent rhythm-pattern percussion. | Harmony inference, maqam-aware voicing, style-aware bass/guitar/drums and production-quality arrangement. |
| Instrument profiles | Initial 44 selector/profile templates and an extensible catalog foundation exist. | Instrument-specific recognition, technique detectors, polyphonic engines and global catalog coverage. |
| VSTGUI | Editor descriptor/resources and controls exist in the bundle path. | Actual opening/interaction in Cubase AI 16, FL Studio and Ableton Live Lite. |
| CI | Ubuntu build/native tests/VSTGUI descriptor/offline pitch tests passed on run 51676130291. | Windows result for the current head remains pending/in progress in the last inspected snapshot; do not infer it from an earlier run. |

### Universal instrument requirement

The long-term target is all musical instruments and traditions worldwide, including regional/traditional, orchestral, plucked, bowed, keyboard, wind, brass, percussion, electronic, sampled, synthesized, hybrid, historical, contemporary and user-defined instruments. The registry is open-ended and the starter 44 entries are not exhaustive.

Support is capability-specific: identification, monophonic/polyphonic transcription, range/tuning, articulation, ornaments, expression, MIDI mapping, arrangement behavior and named-library playback each require independent evidence. No selector entry is evidence of a working detector.

### First experimental release gate

The first build for user testing is intentionally limited to the capabilities actually implemented and passing platform CI. It must be labelled experimental. Before calling it ready, confirm Windows CI and inspect the exact artifact; then test editor opening, live MIDI reception, capture and lead-only export in at least one real DAW. A build artifact is not a host-verified product.

The earlier audit table and its original "no integrated production engine" statements describe the 2026-11-29 baseline only; use this addendum for the later branch state.


### Multi-track MIDI export addendum (2026-12-25)
The core exporter now exposes `encodeArrangement()` for a completed set of generated `ArrangementTrack` lanes. It uses the existing multi-track projector and Type-1 writer and has regression coverage for separate Lead, Bass and Percussion tracks. This does **not** change the first-release Take UI: its worker/button still exports only the captured Lead. UI/worker integration and real-DAW playback verification remain open.
