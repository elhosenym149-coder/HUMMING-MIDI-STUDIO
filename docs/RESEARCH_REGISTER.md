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
- **Use:** requirements and prototype study only.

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

## Dependency adoption checklist
Record package/model/version, source, license and redistribution terms, supported platforms, build integration, security/maintenance, benchmark, alternatives, and ADR reference before adoption.
