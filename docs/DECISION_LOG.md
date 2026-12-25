# HMS — Architecture Decision Log

## ADR-0001 — Independent repository and product identity
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** HMS owns its repository, architecture, dependencies, tests, release history, and roadmap.
- **Rationale:** HMS focuses on humming/voice and drawing to expressive MIDI; MAI focuses on MIDI composition and musical knowledge/recipes.
- **Consequences:** HMS is not a MAI fork, branch, or subdirectory. MAI is a research reference only; no automatic code or dependency transfer.

## ADR-0002 — Evidence-based implementation status
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** Classify work as proposed, researched, implemented, built, tested, or verified.
- **Consequences:** A successful build does not prove musical accuracy, real-time performance, or DAW compatibility. Evidence must be recorded.

## ADR-0003 — UMEM as canonical musical boundary
- **Status:** Accepted direction; detailed schema pending | **Date:** 2026-11-28
- **Decision:** Preserve continuous pitch, microtonal behavior, expression, timing, confidence, and provenance before MIDI translation.
- **Consequences:** Review UMEM v0 before freezing production interfaces.

## ADR-0004 — Separate live and offline execution policies
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** Share domain contracts but allow different algorithms, buffering, look-ahead, and scheduling.
- **Consequences:** Measure live latency; never infer it from offline benchmarks or documentation estimates.

## ADR-0005 — FL Studio as first DAW target
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** Validate FL Studio first; other DAWs are later targets.
- **Consequences:** Compatibility claims require tests in a recorded FL Studio environment.

## ADR-0006 — UMEM v0 conceptual proposal
- **Status:** Proposed; not frozen | **Date:** 2026-11-28
- **Decision:** Use the UMEM v0 proposal as the working design baseline for requirements decomposition and prototype evaluation.
- **Rationale:** HMS needs a DAW-independent representation that preserves continuous pitch, time semantics, expression, uncertainty, and provenance.
- **Consequences:** This proposal does not authorize production implementation against an unstable schema. Canonical pitch unit, timebase, curve ownership/interpolation, event lifecycle, serialization, and MIDI projection remain open decisions. Resolve them through review and explicit follow-up ADRs before freezing interfaces.

## ADR-0007 — Framework-independent first implementation direction
- **Status:** Proposed | **Date:** 2026-11-28
- **Decision proposal:** Keep the HMS domain and analysis core independent of JUCE and any DAW SDK; begin with an offline native C++17 vertical slice. Implement a replaceable F0 estimator interface and evaluate an independently authored YIN-family baseline against offline pYIN/CREPE comparators.
- **Rationale:** This limits license exposure, keeps the core portable, and permits controlled comparison before committing to a model/runtime.
- **Consequences:** No plugin framework, pitch library, pretrained model, or audio-capture library is adopted by this ADR. Revisit VST3 SDK 3.8+ for a later thin adapter after core contracts stabilize. JUCE requires a separate AGPL/commercial licensing decision.

## ADR-0008 — UMEM v0.2 semantic contract proposal
- **Status:** Proposed; not frozen | **Date:** 2026-11-28
- **Decision proposal:** Canonical pitch in cents relative to A4=440 Hz, retain raw Hz observations, use signed 64-bit nanosecond timeline timestamps with explicit source sample references, nest note-owned curves, separate analysis hypotheses from committed editable events, and use versioned JSON for the first interchange format.
- **Rationale:** These choices preserve microtonal pitch, sample provenance, deterministic time conversion, clear curve ownership, and a manageable first implementation.
- **Consequences:** See UMEM_CONTRACT_DECISIONS.md. Contract approval, schema validation, and round-trip tests are still required before freezing production interfaces.

## ADR-0009 — UMEM JSON serialization library candidate
- **Status:** Proposed candidate; not adopted | **Date:** 2026-11-28
- **Decision proposal:** Evaluate nlohmann/json v3.12.0 as the UMEM JSON parser/serializer, with project-owned semantic validation and no separate JSON Schema runtime dependency in the first slice.
- **Evidence:** Official v3.12.0 release and tag-specific MIT license inspected; release asset SHA-256 values recorded in TECHNOLOGY_ASSESSMENT.md.
- **Rationale:** Header-only C++ library with a permissive MIT license and C++17 support; keeps serialization implementation manageable without making the UMEM domain depend on the parser API.
- **Consequences:** No dependency is adopted by this proposal. Before adoption, choose vendoring or package management, verify archive/signature/checksum, record notices, and test Windows/Ubuntu builds. UMEM invariants must be validated independently of JSON parsing.

## ADR-0010 — Experimental trajectory frame-time semantics
- **Status:** Accepted for the experimental trajectory format only; not a UMEM decision | **Date:** 2026-11-28
- **Decision:** In `hms.pitch_trajectory.experimental.v0`, `time_ns` identifies the analysis-window start and `pitch_reference_time_ns` identifies the nominal window center. The document declares both conventions, records frame size/hop and estimator identity/parameters, and includes a fixture ID. Synthetic annotation CSVs use the same window-start key while their reference F0 is evaluated at the window center; a sidecar records both conventions and SHA-256 hashes.
- **Rationale:** The estimator consumes a finite analysis window, so a single timestamp ambiguously conflates the frame's grid anchor with the nominal instant represented by the pitch estimate. Separate fields prevent silent alignment shifts in offline comparisons.
- **Consequences:** Evaluators continue to join on the exact window-start grid key. Reports and human annotation adapters must preserve the center-reference semantics. This is experimental metadata only; UMEM time semantics remain under ADR-0008 review.

## ADR-0011 — Full JSON Schema validation in CI (test-only)
- **Status:** Accepted for CI/test tooling only; not a product dependency | **Date:** 2026-11-28
- **Decision:** Use a hash-pinned Python `jsonschema` Draft 2020-12 validator in CI to validate the UMEM draft schema and example, alongside HMS-owned semantic validation. The exact direct/transitive versions and licenses are recorded in `SCHEMA_VALIDATOR_DEPENDENCIES.md` and `requirements-ci-schema.txt`.
- **Rationale:** JSON parsing and local-reference checks do not prove that the schema itself is valid or that documents conform to its declared constraints. A standards-based validator catches schema and structural failures without introducing a runtime dependency.
- **Consequences:** The packages are installed only in the CI test job; they are excluded from the native core, application runtime, and end-user packaging. Changing this set requires a version/license/hash review. UMEM remains a draft and this ADR does not freeze its contract.

## ADR-0012 — UMEM provenance graph and calibrated confidence constraints
- **Status:** Proposed for contract review; not accepted/frozen | **Date:** 2026-11-29
- **Decision proposal:** Require at least one track in a UMEM document; allow provenance inputs to reference source records or other provenance records; reject self-reference and cycles; when confidence is marked as a calibrated probability, require the 0..1 scale and a value in [0, 1].
- **Rationale:** These rules make the first document useful for musical content, preserve multi-stage processing lineage without permitting cyclic provenance, and prevent arbitrary confidence scores from being mislabeled as probabilities.
- **Consequences:** Implemented in the draft semantic validator and schema tests only. Review the graph semantics and confidence calibration contract before any UMEM freeze; no production C++ validator is implied.

## ADR-0013 — Parser-independent C++ UMEM boundary
- **Status:** Proposed for architecture review; not accepted/frozen | **Date:** 2026-11-29
- **Decision proposal:** Keep the UMEM domain model and semantic validator independent of JSON libraries. Place UTF-8 JSON syntax and structural decoding/encoding behind a narrow codec adapter. Separate syntax/structural diagnostics from cross-record and musical-domain diagnostics. Preserve explicit extension values through a library-neutral domain representation.
- **Rationale:** HMS must preserve continuous pitch, microtonal values, expression curves, sample provenance, confidence semantics, and stable IDs without binding the core to a serialization implementation. This also permits a future parser replacement without changing analysis or MIDI adapters.
- **Consequences:** No C++ UMEM implementation or JSON dependency is adopted by this proposal. nlohmann/json v3.12.0 remains a candidate only. The detailed boundary, validation ownership, test matrix, and unresolved draft-contract points are recorded in UMEM_CPP_BOUNDARY_DESIGN_2026-11-29.md. Implementation begins only after the UMEM contract review resolves the listed blockers.

## ADR-0014 — UMEM v0.2 contract review recommendations
- **Status:** Proposed for review; not accepted/frozen | **Date:** 2026-11-29
- **Decision proposal:** Define document-wide uniqueness for track/event IDs; prohibit collisions between source and provenance IDs because their input-reference namespace is untyped; permit empty tracks but require at least one track; permit empty source/provenance collections only when no committed event requires them; treat absent/null confidence as equivalent unknown; require offline audio sources to carry duration; define source spans as end-exclusive with the current floor-duration/ceiling-sample-end convention; reject duplicate JSON keys and unknown fields outside explicit extensions; preserve array order and use a provenance DAG independent of record-array order.
- **Rationale:** These decisions remove ambiguity in reference resolution, project initialization, confidence semantics, sample boundaries, strict decoding, and provenance execution.
- **Consequences:** No schema change or implementation is implied by this proposal. Detailed reasoning and current implementation gaps are recorded in UMEM_V0.2_CONTRACT_REVIEW_2026-11-29.md. Accept or revise each rule before freezing UMEM or implementing a contract-conformant C++ codec.


## ADR-0015 — Local Knowledge Packs and Universal MIDI Composer
- **Status:** Accepted direction for specification; implementation and pack schema pending | **Date:** 2026-12-25
- **Decision:** Extend the existing HMS performance/arrangement/event/MIDI path into one Universal MIDI Composer & Transformer. Consume selected musical knowledge from `maqam-stream-ai` through versioned, portable Knowledge Packs and an HMS-owned adapter/local index. Import free MIDI collections only when their license/source is recorded and compatible.
- **Rationale:** HMS should reuse the structured maqam, rhythm, style, instrument, melody, harmony and arrangement knowledge already being developed, while remaining self-contained and usable offline after packs are installed. A local content-indexed MIDI library can add real pattern examples without turning random loops into unreviewed musical rules.
- **Consequences:** No mandatory runtime/network dependency on `maqam-stream-ai`; no automatic transfer of its runtime code, third-party dependencies, models, samples or licenses. Pack schema/version, source commit, provenance, license, confidence and review state are mandatory. Only eligible reviewed records can drive production suggestions; research-only records remain labeled. Existing `MultiInstrumentArrangementEngine`, event contracts, instrument profiles, multi-track projector and MIDI writer are extended rather than duplicated. This ADR specifies direction only; no new composition capability is claimed implemented by this documentation change.
- **User-visible behavior:** maqam/tonic/melody/register locks, chord and independent harmony-line generation, bass/rhythm roles, deterministic Regenerate/Variation, candidate A/B comparison, and non-destructive MIDI Transform.

## Pending decisions
- Formal acceptance/freeze of UMEM v0.2 semantics and JSON schema.
- Exact audio decoder and file-format support.
- Compiler/CI matrix and supported operating systems.
- Exact pitch estimator after controlled evaluation.
- Microtonal MIDI transport: MPE, pitch bend/channel allocation, fallback.
- Corpus annotations and quantitative thresholds.
- Adoption and packaging of a C++ JSON codec dependency.
