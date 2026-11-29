# HMS — UMEM v0 Contract Decisions (Review Draft)

**Version:** 0.2-draft  
**Status:** Proposed engineering contract; not frozen and not implemented.

## 1. Canonical pitch
Proposal: use continuous cents relative to A4 = 440 Hz as canonical musical pitch:
pitch_cents_a4 = 1200 * log2(frequency_hz / 440.0).

Preserve frequency_hz for acoustic observations. midi_key_hint is derived compatibility metadata only and never replaces continuous pitch. This makes octave and microtonal offsets linear while retaining raw Hz. The A4 reference is a schema constant; changing it requires migration.

## 2. Canonical time
Proposal: signed 64-bit integer nanoseconds from source/document timeline origin for event and curve timestamps. Preserve exact source coordinates separately as sample_index and sample_rate_hz. Tempo/beats/ticks are optional musical projections, never the canonical clock. MIDI tick conversion requires an explicit tempo map and PPQ.

## 3. Curve ownership
A note owns its pitch and expression curves as nested ordered series; do not duplicate the same curve as a sibling event. Standalone curves are allowed only when independently meaningful outside a note (for example, a global controller or gesture lane). Curves declare units, interpolation, and endpoint behavior. Initial interpolation: linear only. No implicit extrapolation.

## 4. Event lifecycle
Separate analysis hypotheses from the editable UMEM document. Analysis output may contain candidates, alternatives, and confidence. UMEM contains committed/editable events. Stable event IDs persist through edits when identity is preserved. Rejected hypotheses remain in the analysis report/provenance, not as active musical events.

## 5. Confidence and uncertainty
Every confidence value declares kind, value, scale/range, method, method_version, and calibrated_probability boolean. Confidence is not a probability unless calibration has been measured. Missing confidence remains unknown/null, never silently 1.0. If the declared scale is 0..1, the value must be within [0, 1] regardless of calibration; if calibrated_probability is true, the scale must be 0..1.

## 6. Source and provenance
Every source reference has stable ID and source type. Audio references retain sample rate, channel layout, duration, and optional content hash. For a source with N frames at sample rate R, the proposed integer duration encoding is floor(N × 1,000,000,000 / R) nanoseconds; when checking an exclusive sample-end index against that floor-truncated duration, derive the maximum sample count with ceil(duration_ns × R / 1,000,000,000). This keeps the final valid sample boundary from being rejected due solely to nanosecond truncation. The exact rounding convention remains part of the UMEM review, not a frozen contract. Processing provenance records algorithm/model identity, version, parameters, and input/output references. Do not embed private source audio by default; store a reference, hash, and access policy.

## 7. MIDI projection
First slice projects notes to standard MIDI 1.0 note-on/off with documented nearest-key approximation and an explicit pitch-error report. Projection must not rewrite source UMEM. Pitch bend/MPE is deferred until tuning convention, bend range/RPN, channel allocation, overlap policy, and host/instrument compatibility are tested.

## 8. Serialization
Proposal: versioned UTF-8 JSON for first interchange/debug format. Require explicit schema_version, integer nanosecond timestamps, finite numeric values, stable IDs, explicit units/enums. Reject unknown required fields; preserve safe optional extensions. Defer binary serialization until evidence justifies it.

## 9. First-slice minimum schema
Document envelope/source metadata; one or more tracks; committed monophonic note events; start/end nanoseconds; continuous cents and optional Hz; optional MIDI key hint; confidence/voicing summary; optional note-owned pitch samples; provenance references.

Maqam labels, modulation graphs, polyphonic candidate graphs, MPE routing, and drawing gestures remain extensions, not blockers.

## 10. Contract tests
1. Hz/cents round-trip within declared floating-point tolerance.
2. A4 = 0 cents; octave = 1200 cents; quarter-tone = 50 cents.
3. Nanosecond/sample conversion deterministic when sample rate is explicit.
4. Serialization round-trip preserves defined fields and stable IDs.
5. Continuous pitch survives without MIDI-key quantization.
6. Raw and interpreted pitch remain separate.
7. Curve order, units, interpolation, and endpoints validate.
8. MIDI projection reports loss and does not mutate UMEM.
9. Unknown confidence remains unknown.
10. Reject NaN/infinite values and invalid time ranges.

## 11. Draft schema artifact
A review-only JSON Schema and illustrative document now exist:
- [UMEM_SCHEMA_DRAFT.md](UMEM_SCHEMA_DRAFT.md)
- [umem-v0.2-draft.schema.json](../schemas/umem-v0.2-draft.schema.json)
- [umem-v0.2-draft.example.json](../examples/umem-v0.2-draft.example.json)

The schema does not replace domain validation. Relational constraints and source/provenance reference resolution are listed in UMEM_SCHEMA_DRAFT.md.

## 12. Remaining review points and proposed resolutions
- **Timestamp signedness:** proposed resolution is signed 64-bit nanoseconds, allowing pre-roll and negative offsets. No unsigned timestamp variant in v0.
- **Audio source spans:** proposed rule is that every audio-derived event/observation carries a source reference and source sample interval; manually created events may omit it but must retain edit provenance.
- **JSON parser/serializer:** nlohmann/json v3.12.0 is the current MIT-licensed candidate, not adopted. If approved, it will remain an infrastructure adapter; HMS domain validators own semantic invariants.
- **JSON Schema runtime:** proposal is to avoid a second runtime dependency in v0 and validate required UMEM invariants in the domain layer. A schema file may still be used for documentation/interchange tests.
- **Interpolation:** linear interpolation only in v0; cubic/spline interpolation deferred until there is a use case and numerical/round-trip test coverage.

## 14. Detailed contract review
A focused review of implementation-sensitive ambiguities has been recorded in [UMEM_V0.2_CONTRACT_REVIEW_2026-11-29.md](UMEM_V0.2_CONTRACT_REVIEW_2026-11-29.md). It proposes document-wide track/event identity, collision-free source/provenance IDs, empty-collection semantics, absent/null confidence behavior, required offline audio duration, end-exclusive sample spans, strict duplicate-key/unknown-field handling, and provenance DAG ordering.

These are recommendations only. They do not amend the schema or freeze v0.2 until ADR-0014 is explicitly accepted and the schema, example, semantic validator, and contract tests are updated together.

## 13. Contract freeze gate
Before production interfaces are frozen:
1. Review and accept or revise the proposals above in an explicit ADR.
2. Define the complete v0 JSON document shape and migration policy.
3. Add schema/semantic validation tests, including invalid and unknown-field behavior.
4. Add round-trip tests that preserve continuous pitch, sample provenance, event IDs, and curves.
5. Verify the contract with the first audio-derived fixture and its trajectory.

Until these steps are complete, this document remains a proposal and production interfaces must not be frozen.
