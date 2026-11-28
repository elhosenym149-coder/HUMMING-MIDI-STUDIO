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
- Frame-level pitch/voicing evaluator with strict input validation, log-domain cents error stability, deterministic synthetic annotations, hash-bearing timing sidecars, and end-to-end metric checks. The pYIN comparator now uses the same metrics and explicit frame alignment. Expanded tests are committed; fresh CI execution remains pending because three consecutive validation runs created Windows/Ubuntu jobs that ended before runner assignment (zero steps, runner_id 0). No human corpus or numeric acceptance thresholds exist yet.
- UMEM v0.2 contract-semantics proposal, review-only JSON Schema/example with signed-int64 timestamp/sample bounds, expanded dependency-free semantic validator, and negative tests for malformed types, tempo, provenance, curves, and sample-duration boundaries. Full Draft 2020-12 schema validation is now wired into CI with a hash-pinned test-only dependency set; latest CI execution remains pending.
- nlohmann/json v3.12.0 official release, tag-specific MIT license, and published artifact checksums reviewed as a candidate only.
- Minimal C++17/CMake toolchain probe, CTest contract test, and Windows/Ubuntu GitHub Actions workflow.
- Deterministic synthetic WAV fixture generator for silence, stable tones, harmonics, glide, vibrato, and seeded noise; SHA-256 manifest and reproducibility test.

## 2. Gate status
| Gate | Required evidence | Current status |
|---|---|---|
| G0-01 Requirements baseline | Requirements reviewed and priorities confirmed | Draft exists; user/product review and numeric acceptance targets pending |
| G0-02 UMEM contract | Pitch/time/curve semantics and serialization resolved | Detailed proposal, draft JSON Schema, full Draft 2020-12 validator tests, and expanded semantic checks exist; fresh CI evidence, formal review, round-trip tests, production C++ validator strategy, and ADR approval pending |
| G0-03 Technology research | Comparative study of audio/pitch/MIDI/plugin technologies | Desk research recorded; earlier isolated YIN + PCM16 WAV probe passed synthetic checks on Windows/Ubuntu. Shared-metric pYIN comparator is prepared but not yet run on 1.0.1; CREPE and human-humming benchmark remain pending |
| G0-04 License review | Exact license/provenance review for dependencies, models, datasets | nlohmann/json remains candidate only. A hash-pinned, MIT/PSF-2.0 test-only JSON Schema dependency set is reviewed and adopted for CI only; no production/runtime dependency, pretrained model, or dataset is adopted. Other candidate/model/weight reviews remain pending |
| G0-05 Evaluation plan | Annotated corpus, metrics, fixture governance, thresholds | Protocol, governance, frame-level evaluator, synthetic annotation timing/hash metadata, and shared-metric pYIN comparator implemented; latest CI pending; consented pilot corpus, human annotations, and thresholds pending |
| G0-06 Prototype inventory | Exact artifact versions, hashes, source status, inspection notes | Historical inspection notes exist; original archive reacquisition and SHA-256 pending |
| G0-07 Architecture approval | Review module boundaries, live/offline split, DAW boundaries | Proposed boundaries documented; formal ADR confirmation pending |
| G0-08 Implementation plan | Approved vertical slice, repository structure, build/test strategy | Detailed plan drafted and linked to HMS-REQ IDs in VERTICAL_SLICE_PLAN.md. The earlier C++ configure/build/CTest, fixture, WAV-to-pitch, segmentation, and MIDI parse-back chain passed on Windows/Ubuntu. Later evaluator, UMEM, schema-validator, and timing-provenance changes are committed but unverified: three Actions runs failed before runner assignment with zero steps. Production implementation remains gated on UMEM review |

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
- No production/runtime library, pretrained model, dataset, or external product code is adopted by this review. The only new dependency set is pinned and hash-verified for CI schema tests; it is not shipped or linked into HMS.
- No production audio engine, real-humming accuracy, latency, audio-quality, or FL Studio result is claimed. The earlier experimental YIN pipeline passed synthetic-only checks; the latest evaluator/schema changes remain unverified because runners did not start.
- The evaluation corpus and thresholds do not yet exist.

## 6. Closure rule
Stage 0 closes only when every gate has an evidence reference or an explicitly approved deferral with rationale and impact. A checkbox alone is not evidence.
