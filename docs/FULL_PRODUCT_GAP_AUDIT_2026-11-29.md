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
