# HMS — Research & Evidence Register

## Evidence labels
- **Inspected:** source/artifact directly reviewed.
- **Reported:** information from prior discussion or artifact documentation, not freshly reproduced here.
- **Candidate:** possible future research target.
- **Adopted:** approved dependency/design choice requiring a decision record.

## Reference projects

### HMS prototype archive
- **State:** Inspected historical artifact.
- **Reported contents:** JUCE 8.0.4 / C++17, audio input and MIDI output, YIN-style pitch estimation, 2048-sample window and 512-sample hop, monophonic frequency-to-MIDI, eight fixed maqam options, Strict / Expressive / Raw modes, gate threshold, and pitch-bend RPN configuration.
- **Evidence boundary:** archive documentation indicated build and tests had not occurred. Latency was not independently measured. This is not the production architecture and no capability is considered verified.
- **Use:** requirements and prototype study only. Original archive/hash still needs reacquisition and verification.

### MAQAM MIDI AI (MAI)
- Repository: https://github.com/elhosenym149-coder/MAQAM-MIDI-AI-VST3
- **State:** Inspected separately in prior engineering review.
- **Research value:** ScoreDocument concepts, KnowledgeGraph/KnowledgeEngine separation, MIDI writing, plugin build/CI practices.
- **Limitations relevant to HMS:** reviewed score model was limited for continuous microtonal pitch, trajectories, per-note expression, confidence, and source provenance.
- **Rule:** no fork, copied source, or dependency transfer. Any future proposal requires provenance, license, technical review, and explicit approval.

### AI Instrument Architect
- Repository: https://github.com/elhosenym149-coder/AI-Instrument-Architect
- **State:** Inspected separately in prior engineering review.
- **Research value:** audio inspection, metadata, signal metrics, hashing, and report generation.
- **Limitations:** inspected MVP did not establish advanced instrument recognition, note transcription, or professional virtual-instrument reconstruction.
- **Rule:** research reference only; not an HMS dependency.

## Technology research
- Comparative desk research and initial recommendations: [TECHNOLOGY_ASSESSMENT.md](TECHNOLOGY_ASSESSMENT.md).
- Initial offline evaluation protocol and corpus governance: [EVALUATION_PLAN.md](EVALUATION_PLAN.md).
- Proposed detailed UMEM contract semantics: [UMEM_CONTRACT_DECISIONS.md](UMEM_CONTRACT_DECISIONS.md).
- Current candidates include native C++17 core, independently authored YIN-family estimator, librosa pYIN/CREPE evaluation comparators, miniaudio for future capture, and VST3 SDK 3.8+ for a later adapter.
- JUCE, aubio, and Essentia have license constraints that make them unsuitable as unreviewed default dependencies.
- **No third-party dependency, pretrained model, or dataset has been adopted.** Exact versions, transitive dependencies, model weights, and distribution terms require review before adoption.

## Research questions
| Area | Questions | Adoption gate |
|---|---|---|
| Pitch/F0 | Accuracy on humming, breathy voices, slides, vibrato, noise? | Annotated benchmark |
| Onset/offset | Boundary inference for legato and continuous humming? | Timing evaluation |
| Denoising | Improve pitch accuracy without removing harmonics? | Paired tests |
| Maqam | Encode maqam, tonic, modulation, ambiguous intonation? | Musician-reviewed corpus |
| Microtonal MIDI | Which output strategy works in target hosts/instruments? | Compatibility tests |
| Polyphony | Which scenarios can be supported reliably? | Multi-pitch benchmark |
| Drawing | Map geometry, speed, curvature to musical gestures? | Reproducible gesture suite |
| Plugin framework | Best support for audio/MIDI/host workflows? | Build, license, host review |

## pYIN comparator experiment
- Optional reproducible comparator script: `tools/compare_pyin.py`; outputs a version-stamped JSON report using the shared HMS frame evaluator, verifies frame alignment and fixture hashes, records frame-anchor/window-center conventions, and remains outside the normal native build. Use `--require-librosa-version 1.0.1` for the pending current-version run.
- Exploratory synthetic comparison completed with librosa 0.11.0 (ISC) in a local Python 3.13.5 / NumPy 2.3.5 environment: [PYIN_EXPLORATORY_COMPARISON.md](PYIN_EXPLORATORY_COMPARISON.md).
- Current upstream librosa 1.0.1 was identified and its release/license/API inspected (released 2026-11-12; ISC; Python >=3.12). Its documented pYIN default resolution is 0.1 semitone, while the HMS comparison script explicitly uses 0.05; the script's explicit setting must remain recorded in every comparison. Version 1.0.1 has not been run in this environment. See [COMPARATOR_RESEARCH_2026-11-28.md](COMPARATOR_RESEARCH_2026-11-28.md). pYIN remains evaluation-only; no package is adopted.
- CREPE's original repository describes a monophonic time-domain CNN pitch tracker and advertises MIT licensing for the package. This is not sufficient to approve pretrained weights: weight provenance, exact artifact/license terms, TensorFlow/runtime compatibility, and reproducibility remain unresolved. CREPE has not been run; see [COMPARATOR_RESEARCH_2026-11-28.md](COMPARATOR_RESEARCH_2026-11-28.md).

## Experimental pitch estimator
- Isolated C++17 YIN baseline, PCM16 WAV reader, and offline diagnostic CLI: [YIN_BASELINE_EXPERIMENT.md](YIN_BASELINE_EXPERIMENT.md).
- This is an experiment only; it is not the selected or production estimator. Real humming evaluation and comparator benchmarks remain pending.

## Serialization library research
- nlohmann/json v3.12.0 was inspected at its official GitHub release and tag-specific MIT license; published single-header/include archive checksums were recorded. Release asset checksums are recorded in TECHNOLOGY_ASSESSMENT.md.
- Status: candidate only; not vendored, linked, or adopted. The library provides JSON parsing/serialization, not UMEM semantic validation; HMS must own the invariant checks.

## Synthetic fixture tooling
- Deterministic WAV fixture generator and reproducibility test: [SYNTHETIC_FIXTURES.md](SYNTHETIC_FIXTURES.md).
- Fixtures are synthetic-only plumbing/algorithm test inputs, not a substitute for human humming recordings or musician-reviewed annotations.

## Dependency adoption checklist
Record package/model/version, source, license and redistribution terms, supported platforms, build integration, security/maintenance, benchmark, alternatives, and ADR reference before adoption.
