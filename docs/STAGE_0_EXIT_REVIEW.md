# HMS — Stage 0 Exit Review

**Review date:** 2026-11-28  
**Current decision:** Stage 0 remains open. The desk-research and contract-proposal work has advanced, but evidence-dependent gates remain.

## 1. Completed in repository
- Independent repository and project identity.
- Project charter, target architecture, module map, and conceptual data flow.
- Staged roadmap, founding decision log, research/evidence register, verification and contribution rules.
- Traceable draft product requirements.
- UMEM v0 conceptual proposal.
- Initial comparative technology and licensing assessment.
- Cross-platform C++17/CMake/CTest toolchain passed on Windows and Ubuntu.
- Deterministic synthetic WAV generator passed reproducibility tests on both CI platforms.
- Isolated YIN baseline, PCM16 WAV reader, diagnostic CLI, continuous pitch trajectory JSON, silence/noise rejection, and malformed-input rejection passed CI on both platforms.
- Experimental gap-based note-hypothesis segmentation is implemented as a separate Python research tool and passes two-note, glide, vibrato, and silence integration tests on Windows/Ubuntu CI; it is not a production event engine.
- Experimental MIDI 1.0 projection and independent parse-back tests pass on Windows and Ubuntu; two synthetic notes map to MIDI keys 57 and 64 with explicit projection-loss reporting. No FL Studio test is claimed.
- Successful end-to-end MIDI run: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46179218283.
- Initial offline evaluation protocol, corpus governance, annotation fields, and metric definitions. A consent/privacy-aware human humming pilot capture and double-annotation protocol is now documented; it is preparation only, and no human recordings or annotations have been collected.
- Dependency-free frame-level pitch/voicing evaluation harness, strict input validation, and positive/negative unit tests; deterministic synthetic annotation generation and end-to-end metric checks have been added. A temporary PR validation run failed immediately before runner startup on both Windows and Ubuntu jobs (no job logs or steps); retry behaved identically. The PR was closed without merging. Cross-platform validation remains pending; real annotations and numeric acceptance thresholds remain pending.
- UMEM v0.2 contract-semantics proposal, review-only JSON Schema/example with explicit signed-int64 timestamp/sample bounds, dependency-free reference semantic validator, and positive/negative smoke tests; explicit proposals cover audio source spans, signed nanosecond time, linear-only v0 curves, and JSON validation boundaries. The semantic validator and negative tests were further hardened for malformed integer types, signed-int64 ranges, and unhashable references on 2026-11-28; latest CI execution remains pending.
- nlohmann/json v3.12.0 official release, tag-specific MIT license, and published artifact checksums reviewed as a candidate only.
- Minimal C++17/CMake toolchain probe, CTest contract test, and Windows/Ubuntu GitHub Actions workflow.
- Deterministic synthetic WAV fixture generator for silence, stable tones, harmonics, glide, vibrato, and seeded noise; SHA-256 manifest and reproducibility test.

## 2. Gate status
| Gate | Required evidence | Current status |
|---|---|---|
| G0-01 Requirements baseline | Requirements reviewed and priorities confirmed | Draft exists; user/product review and numeric acceptance targets pending |
| G0-02 UMEM contract | Pitch/time/curve semantics and serialization resolved | Detailed proposal and draft JSON Schema exist; formal review, full JSON Schema validation, production C++ validator strategy, and ADR approval pending |
| G0-03 Technology research | Comparative study of audio/pitch/MIDI/plugin technologies | Desk research recorded; isolated YIN + PCM16 WAV probe passes tone, harmonic, silence, glide, vibrato, trajectory, and invalid-input checks on Windows/Ubuntu; exploratory pYIN 0.11.0 comparison documented; repeat with current 1.0.1, compare CREPE, and run real-humming benchmark pending |
| G0-04 License review | Exact license/provenance review for dependencies, models, datasets | Major candidate license constraints identified; nlohmann/json v3.12.0 tag/license/checksum reviewed as a candidate; other exact-version/transitive reviews pending; no dependencies adopted |
| G0-05 Evaluation plan | Annotated corpus, metrics, fixture governance, thresholds | Protocol, governance, and frame-level metrics harness documented/tested; synthetic fixture generator added; consented pilot corpus, human annotations, and thresholds pending |
| G0-06 Prototype inventory | Exact artifact versions, hashes, source status, inspection notes | Historical inspection notes exist; original archive reacquisition and SHA-256 pending |
| G0-07 Architecture approval | Review module boundaries, live/offline split, DAW boundaries | Proposed boundaries documented; formal ADR confirmation pending |
| G0-08 Implementation plan | Approved vertical slice, repository structure, build/test strategy | Detailed plan drafted and linked to HMS-REQ IDs in VERTICAL_SLICE_PLAN.md; Windows/Ubuntu C++ configure/build/CTest, synthetic fixture generation, WAV-to-pitch probe, trajectory, note hypotheses, MIDI projection/parse-back, and invalid-input tests pass; compiler identity/version and CMake version are emitted in CI logs; production implementation remains gated on UMEM review |

## 3. Current technical direction (not final adoption)
1. Framework-independent native C++ core; C++17 is the starting compatibility baseline.
2. Offline monophonic Voice-to-MIDI first; no plugin or live-capture requirement in the first slice.
3. Independently authored YIN-family baseline behind a replaceable estimator interface.
4. librosa pYIN and CREPE as offline comparison candidates, not shipped dependencies.
5. VST3 SDK 3.8+ as a later adapter candidate; JUCE is not a mandatory core dependency.
6. UMEM v0.2 proposal uses cents relative to A4 and integer nanosecond timeline coordinates, pending ADR approval.

## 4. Next execution sequence
1. Reacquire the original prototype archive and record SHA-256, size, source, and exact contents.
2. Review and resolve the remaining UMEM contract points; freeze only through an explicit ADR and full schema/semantic tests.
3. Compare YIN baseline, pYIN, and CREPE on identical synthetic fixtures.
4. Acquire consented human humming fixtures and prepare reviewed annotations.
5. Finalize the vertical-slice task plan linked to HMS-REQ IDs and authorize production implementation.

## 5. Explicit non-claims
- Documentation does not mean the product is implemented.
- The historical prototype is not accepted as production architecture.
- No library, model, dataset, or external code is adopted by this review.
- No production audio engine, real-humming accuracy, latency, audio-quality, or FL Studio result is claimed. The experimental YIN pipeline has passed synthetic-only checks; the cross-platform CI captures compiler and CMake version information.
- The evaluation corpus and thresholds do not yet exist.

## 6. Closure rule
Stage 0 closes only when every gate has an evidence reference or an explicitly approved deferral with rationale and impact. A checkbox alone is not evidence.
