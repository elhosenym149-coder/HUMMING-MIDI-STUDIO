# UMEM Codec Boundary — Experimental Design Note

**Status:** Design proposal only; not an accepted contract or implementation.
**Scope:** Define the boundary between the JSON interchange layer and the existing C++ UMEM domain model.

## Decision direction

Keep `hms::experimental::umem` independent of any JSON library. A codec adapter may translate JSON values to and from the domain model, but it must not own musical or provenance semantics.

The current C++ model is the domain representation. Do not create a second parallel document model, and do not expose parser-library value types in public HMS headers.

## Proposed layers

1. **Byte/JSON adapter**
   - Accept strict UTF-8 bytes.
   - Parse JSON syntax and report byte offset plus a stable error category.
   - Reject duplicate object keys before conversion; do not silently keep first/last.
   - Preserve integer tokens exactly; reject integer overflow rather than passing through double.
   - Reject NaN/Infinity (not valid JSON numbers).
   - Keep parser-specific exceptions and types inside the adapter implementation.

2. **Structural mapping**
   - Map known JSON fields to the C++ domain structs.
   - Distinguish absent, explicit null, and present values where the draft contract assigns different meaning.
   - Reject unknown fields outside the explicit `extensions` containers.
   - Preserve extension JSON values without coercing large integers to floating point.
   - Never interpret a missing field as a default that changes musical meaning.

3. **Domain validation**
   - Call the existing `validate(const Document&)` after structural mapping.
   - Keep ID uniqueness, reference resolution, graph acyclicity, sample-span bounds, curve ordering, and maqam/tuning constraints in the domain layer.
   - Do not duplicate these rules in a parser adapter.
   - Return all useful diagnostics with JSON Pointer paths where possible.

4. **Canonical serialization**
   - Serialize only a validated domain document.
   - Emit UTF-8 JSON with deterministic object-key ordering.
   - Preserve array order where semantically meaningful.
   - Emit signed timestamps and sample indices as exact JSON integer tokens.
   - Omit unknown/absent optional values according to the eventual contract; do not invent confidence values.
   - Preserve extension values and stable IDs.
   - Do not quantize continuous pitch to MIDI key numbers.

## Suggested internal API shape (not yet committed)

The eventual public surface should be small and parser-neutral:

- `decode_document(bytes) -> DecodeResult<Document>`
- `encode_document(document) -> EncodeResult<Bytes>`

Both result types should carry structured diagnostics. Decode should distinguish syntax errors, structural/type errors, and domain-validation errors. Encode should distinguish invalid domain documents from serialization failures.

The concrete error enum, byte ownership, allocator strategy, and whether encoding returns a byte vector or writes to a sink remain open implementation details. Do not add these declarations to the production API until the JSON contract is approved.

## Round-trip fixture requirements

A single canonical fixture should exercise, at minimum:

- Continuous microtonal pitch in cents plus raw frequency in Hz and a non-authoritative MIDI key hint.
- Note start/end nanoseconds and end-exclusive source sample span.
- Confidence metadata without implying calibration.
- A pitch curve and at least one expression curve.
- A provenance record with parameters and multiple input references (branching/shared ancestry).
- Maqam/tuning interpretation metadata.
- Nested extension objects/arrays, booleans, strings, signed and unsigned integers, and finite floating-point values.

Round-trip assertions should compare semantic domain values, not whitespace or source JSON formatting. A second test should verify canonical output stability: decode -> encode -> decode -> encode must produce byte-identical canonical output.

## Current blockers found during boundary review

The draft artifacts are not yet internally consistent and must not be treated as a frozen interchange contract:

- `examples/umem-v0.2-draft.example.json` represents `provenance` as an array of records, while `schemas/umem-v0.2-draft.schema.json` currently declares `provenance` as a single object.
- The JSON example includes `type: "note"` on each event; the C++ `NoteEvent` model has no corresponding field, which is fine only if the structural adapter explicitly validates the discriminator and does not silently discard unsupported event variants.
- The JSON schema's current signed-int64 bounds are written as rounded decimal literals. The Python hardening proposal corrects these to exact endpoints; the schema artifact must be reconciled before any parser work is considered conformant.
- The schema currently allows generic `extensions` values, while the C++ experimental extension model has stricter representational and finite-number constraints. The accepted extension value domain must be specified explicitly.
- The JSON example omits several C++-represented optional/required semantic details (expression curves, interpretation, extension values); the fixture should be intentionally comprehensive rather than treated as the contract.

These are review findings, not automatic schema changes. Reconcile them through the contract review and ADR process before implementing a codec.

## Dependency policy

No JSON library is adopted by this note. The existing candidate remains a candidate only. Before adoption, review exact version, transitive dependencies, supported platforms, license texts, security posture, and maintenance status. A parser dependency must remain an implementation detail of the adapter.

## Exit criteria

- Approve a single JSON document shape and exact numeric rules.
- Approve absent/null/extension semantics.
- Select and license-review a JSON backend.
- Implement structural mapping and parser-neutral error results.
- Add comprehensive fixture round-trip and canonicalization tests.
- Build and run the actual repository CMake/CTest target on a verified runner.

Until then, the C++ UMEM core and this codec boundary remain experimental.
