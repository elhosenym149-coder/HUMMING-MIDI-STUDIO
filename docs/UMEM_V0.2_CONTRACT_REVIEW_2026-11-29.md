# UMEM v0.2 Contract Review — 2026-11-29

**Status:** Engineering review completed; repository validation executed successfully in CI run 211 on Windows and Ubuntu. Recommendations remain proposed, not accepted or frozen.  
**Scope:** Resolve ambiguities that affect the first parser-independent C++ domain model, semantic validator, and JSON codec.

## Executive result

The current v0.2 draft is coherent enough to guide an experimental domain-model prototype, but it is not yet a stable interchange contract. The recommendations below make ID resolution deterministic, define empty-document behavior, make null/absent confidence predictable, bound audio sample spans, and establish strict JSON decoding behavior.

No recommendation in this document silently changes the current schema. Each proposed contract change must be accepted through the decision log and accompanied by schema and semantic tests before implementation is treated as contract-conformant.

## 1. Identity and reference namespaces

**Proposed rule:**
- `document_id` identifies the document.
- Source IDs are unique among sources.
- Provenance IDs are unique among provenance records.
- Track IDs are unique across the document.
- Event IDs are unique across the document, not merely within a track.
- Source IDs and provenance IDs must not collide because `input_refs` contains untyped string references that may resolve to either kind.
- `provenance.input_refs` may point only to a source ID or another provenance ID.
- Event `provenance_refs` may point only to provenance IDs.
- Source spans may point only to audio sources.
- No implicit reference resolution by array position, display name, or MIDI key.

**Rationale:** global event/track identity and a collision-free source/provenance reference namespace avoid ambiguity in editing, merging, provenance traversal, and future multi-track operations.

**Current state:** the Python reference validator already checks global event IDs, unique track IDs, per-kind source/provenance IDs, and cross-kind source/provenance collisions. The latter was added in the current review branch; the rule is not yet formally accepted.

## 2. Empty collection and document behavior

**Proposed rule:**
- A document must contain at least one track.
- A track may contain zero events; this supports an empty arrangement/target track.
- The sources array may be empty if no event requires an audio source.
- The provenance array may be empty only when there are no committed events; every committed note event must have at least one provenance reference.
- An audio-analysis event must have at least one audio source span.
- A manual/generated event may have no source span, but still requires provenance describing its creation/edit history.

**Rationale:** this supports creating an empty project/track without inventing a source or fake provenance record, while ensuring every committed event has traceable origin.

**Current state:** schema enforces at least one track. The semantic validator requires non-empty event provenance references and audio source references for audio-analysis events. Empty tracks/events and empty source/provenance arrays remain representable subject to those cross-field rules.

## 3. Confidence: absent, null, and calibrated probability

**Proposed rule:**
- Confidence is optional.
- If omitted or explicitly null, confidence is unknown; neither state means zero or one.
- For v0.2 semantic equality, omitted and null are equivalent unknown states. A canonical serializer should omit unknown confidence rather than invent a numeric value.
- A present confidence object must include kind, finite value, non-empty scale, method, method_version, and calibrated_probability.
- A value declared on scale `0..1` must lie in [0, 1], regardless of calibration.
- `calibrated_probability=true` is valid only with scale `0..1` and a value in [0, 1].
- A method score is not a probability merely because its numeric value happens to be between zero and one.

**Rationale:** the model should not falsely imply statistical calibration, and the domain model should not need a tri-state confidence representation in v0.2.

**Current state:** the semantic validator treats absent and null identically. The schema permits either omission or null. The calibrated flag and 0..1 range checks are implemented in the draft validator/schema and passed repository tests in CI run 211; the rule remains review-only pending contract approval.

## 4. Source duration and sample-span boundaries

**Proposed rule:**
- Audio sources in the offline v0.2 document format must declare positive sample_rate_hz, positive channels, and non-negative signed-int64 duration_ns.
- A source span uses an end-exclusive sample interval: `[start_sample, end_sample)`.
- `start_sample` is non-negative; `end_sample` is strictly greater than `start_sample`.
- The span sample rate must equal the referenced audio source sample rate.
- If the source contains N frames at rate R, duration_ns is `floor(N * 1e9 / R)`.
- Since duration_ns is floor-truncated, the maximum permitted exclusive sample endpoint is `ceil(duration_ns * R / 1e9)`; compute this using overflow-safe integer arithmetic in C++.
- Live streams with unknown duration are outside this offline source contract and need a separate source/lifecycle model.

**Rationale:** explicit end-exclusive intervals and one rounding rule prevent off-by-one errors at the final sample.

**Current state:** the Python validator uses the ceiling conversion and checks sample-rate agreement. Audio source duration is still optional in the current schema; making it required is a proposed schema change, not yet applied.

## 5. Timestamp and numeric representation

**Proposed rule:**
- All canonical timeline timestamps are signed int64 nanoseconds.
- Negative timestamps are permitted for pre-roll.
- Sample indices are non-negative signed-int64 values.
- Booleans are never accepted as integers.
- Pitch cents are continuous floating-point values relative to A4=440 Hz; raw observed frequency is separate.
- Non-finite numeric values are rejected.
- The JSON decoder must preserve integer tokens exactly and reject overflow before narrowing; it must not route large integer tokens through double.
- Arithmetic converting samples, timestamps, and durations must use checked or widened integer operations.

**Current state:** schema int64 bounds were corrected to exact decimal endpoints in the review branch. Regression tests for both timestamp boundaries and overflow in sample indices/source duration passed under the pinned Draft 2020-12 validator in CI run 211 on Windows and Ubuntu.

## 6. Curves and event timing

**Proposed rule:**
- A note owns its pitch and expression curves.
- Curve points are ordered by strictly increasing absolute document timestamps.
- Each curve has at least two points in v0.2.
- Every point lies within the owning note's inclusive time interval `[start_ns, end_ns]`.
- Linear interpolation only; no implicit extrapolation.
- Curve point values and timestamps are preserved without snapping or normalization.
- Event intervals are half-open `[start_ns, end_ns)`; curve endpoints may equal event start/end.

**Rationale:** this supports note onset/offset boundaries and deterministic interpolation while avoiding ambiguous extrapolation behavior.

**Current state:** semantic validator checks ordering, event bounds, point count, and linear interpolation. Endpoint inclusion is implicit in the current comparisons and should be stated in the schema documentation.

## 7. JSON strictness and extension preservation

**Proposed rule:**
- UTF-8 JSON is the only v0.2 interchange encoding.
- Reject malformed UTF-8, malformed JSON, duplicate object keys, excessive nesting, and configured resource-limit violations.
- Reject unknown fields everywhere except inside the explicit `extensions` object.
- Preserve extension values through a library-neutral recursive value representation.
- Do not silently discard, coerce, or rewrite unknown extension values.
- Unknown schema versions are rejected; migration is an explicit separate operation.
- JSON object member order is not semantically significant; array order is preserved.

**Rationale:** strict core fields prevent accidental typos from being accepted, while an explicit extension boundary permits controlled forward compatibility.

**Current state:** schema uses strict additionalProperties behavior outside extensions. Duplicate-key rejection and resource limits are not yet implemented; they belong to the future codec adapter contract.

## 8. Provenance graph

**Proposed rule:**
- Provenance records form a directed acyclic graph.
- A provenance record may consume source records or earlier provenance records.
- Self-reference, dangling references, cross-namespace ambiguous IDs, and cycles are invalid.
- The graph is not required to be a single chain; branching and shared ancestors are valid.
- Provenance record order in the JSON array is not authoritative; dependencies are defined by IDs.
- Consumers must topologically process the graph, not assume array order.

**Current state:** the reference validator checks dangling references, self-reference, cross-namespace collisions, and cycles. The cycle detector was changed to iterative traversal to avoid Python recursion limits. Repository semantic tests passed in CI run 211 on Windows and Ubuntu.

## 9. First-slice exclusions

The following remain outside UMEM v0.2 core:
- analysis hypotheses and competing candidate graphs;
- polyphonic voice assignment/overlap graphs;
- maqam modulation histories and full tuning-system graphs;
- MPE channel allocation and pitch-bend routing;
- live-stream source lifecycle and unknown-duration sources;
- drawing gesture data beyond a source reference and explicit extension payload.

These may be represented through versioned extensions or later schema versions, but must not be smuggled into v0.2 core fields without an ADR.

## 10. Gate to C++ implementation

Before a contract-conformant C++ implementation:
1. Accept or revise the recommendations in this review through ADRs.
2. Update schema, example, and semantic validator together.
3. Add positive/negative tests for all accepted rules.
4. Add a complete round-trip fixture containing microtonal pitch, raw Hz, curves, source spans, confidence, provenance branching, maqam/tuning metadata, and extensions.
5. Decide and approve the JSON adapter dependency and packaging policy.
6. Preserve the successful Windows/Ubuntu CI matrix as the regression gate for subsequent contract and codec changes; do not infer real-audio accuracy from synthetic tests.

A parser-independent experimental C++ model may be prototyped only if it is explicitly labeled non-contractual and does not become a production API.

## 11. Status

This is a review recommendation document. UMEM v0.2 remains proposed/draft. No production C++ types, validator, parser, serializer, or round-trip implementation is claimed.
\n\n## Verification update — CI run 211\n\nThe PR #5 head commit `36651765fc75302b452b48b8253b79d56a9b15b4` passed the repository CI matrix on Windows and Ubuntu. Each platform completed the native CMake build, CTest (3/3), and Python unittest suite (86/86), including the Draft 2020-12 schema tests. This execution confirms the current draft-validator and schema tests run successfully; it does not approve the proposed contract rules or establish production codec conformance. Run: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46216934649\n