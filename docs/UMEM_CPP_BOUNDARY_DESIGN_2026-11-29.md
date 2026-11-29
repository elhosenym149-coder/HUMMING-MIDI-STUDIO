# UMEM C++ Boundary Architecture — Design Proposal

**Date:** 2026-11-29  
**Status:** Proposed implementation boundary; not a frozen UMEM contract and not production code.  
**Scope:** C++17 domain model, structural decoding, semantic validation, serialization adapter, and round-trip test strategy.

## 1. Decision summary

HMS should own a parser-independent UMEM domain model and semantic validator. JSON is an interchange format, not the in-memory musical model. A narrowly scoped codec adapter translates between UTF-8 JSON and the domain model. The codec may use a third-party JSON library only behind that adapter; no JSON library types may appear in public UMEM headers.

The first implementation remains C++17 and framework-independent. It must not depend on JUCE, a DAW SDK, the YIN experiment, or a specific JSON library.

This proposal does **not** adopt nlohmann/json v3.12.0. It remains a candidate pending a final packaging, integrity, license-notice, security/update, and Windows/Linux build review.

## 2. Required layer separation

The document lifecycle is:

1. **Transport/input:** obtain UTF-8 bytes from a file, stream, or caller. File I/O is outside the UMEM domain.
2. **JSON syntax decoding:** parse bytes and report malformed JSON, invalid UTF-8, duplicate-key policy violations, and parser resource-limit failures.
3. **Structural decoding:** map the parsed representation into typed UMEM fields. Check required fields, primitive types, enum tokens, integer ranges, and unknown-field policy. Report path-addressed structural diagnostics.
4. **Domain validation:** validate relationships and musical invariants that cannot be decided by parsing one field in isolation.
5. **Domain use:** pass only a validated document to analysis/output services. MIDI projection remains a separate, explicitly lossy adapter.
6. **Serialization:** encode a domain document through the codec. Serialization does not silently repair or mutate the source document.

Syntax/structural failures and semantic failures must be distinguishable in both APIs and tests. A parser successfully producing a document does not mean that document is musically or relationally valid.

## 3. C++17 domain model boundary

Public domain headers should use standard C++17 types only. Do not expose nlohmann::json, rapidjson::Value, parser iterators, or schema-library objects.

Use explicit semantic wrappers where unit confusion is costly:

- TimestampNs — signed 64-bit nanoseconds.
- SampleIndex — non-negative integer sample position; validate conversion/range before storage.
- SampleRateHz — positive integer.
- PitchCentsA4 — continuous cents relative to A4=440 Hz.
- FrequencyHz — finite positive frequency.
- MidiKeyHint — optional integer 0..127, never canonical pitch.
- Stable IDs — distinct aliases/wrappers for document, source, track, event, and provenance IDs where practical.

The model should represent the v0.2-draft fields without adding musical policy to the parser:

- document envelope and explicit timebase;
- source records and source sample spans;
- ordered tracks and committed note events;
- optional confidence metadata (including the distinction between a method score and calibrated probability);
- note-owned pitch and expression curves;
- tempo map and interpretation metadata;
- provenance records and references;
- explicit extension values.

Use std::optional for genuinely optional fields and std::vector for ordered arrays. Preserve array order because track, event, curve-point, tempo-point, and provenance order may be meaningful to the document or user. Do not infer a MIDI channel from a track.

### Extension representation

Unknown top-level/domain fields are rejected for the current strict draft unless the contract explicitly permits them. Forward-compatible data belongs inside the explicit extensions object.

The domain must preserve extension values without leaking a JSON-library type. The implementation may define a small recursive ExtensionValue variant (null, bool, signed/unsigned integer as supported by the contract, finite floating number, UTF-8 string, array, and string-keyed object). If an implementation cannot preserve a value losslessly, it must reject it with a path diagnostic rather than silently discard or coerce it.

## 4. Validation responsibilities

### A. Syntax and structural decoding

The codec/decoder owns:

- JSON syntax and UTF-8 validity;
- top-level required-field presence;
- object/array/string/boolean/number shape;
- exact enum-token recognition;
- integer-vs-boolean distinction;
- signed-int64 timestamp range and non-negative sample-index range;
- required fields and nullable-vs-absent distinctions;
- strict unknown-field handling outside extensions;
- parser limits (document size, nesting depth, string length, and collection counts).

The decoder must not convert an out-of-range JSON integer to a floating-point approximation. It must reject it before narrowing. It must not accept true as integer 1.

### B. Domain semantic validation

A parser-independent UmemValidator owns:

- uniqueness and non-emptiness of IDs in their defined scopes;
- at least one track;
- start_ns < end_ns for every note;
- finite pitch, frequency, confidence, tempo, and expression values;
- positive frequency/sample rate and valid MIDI hint/velocity ranges;
- audio-derived note source-span requirements;
- source references resolving to audio sources where an audio sample span is used;
- source-span ordering, sample-rate agreement, and source-duration bounds;
- strictly increasing pitch/expression curve times within their owning note;
- minimum curve point count and supported interpolation (linear in this draft);
- provenance references resolving to source or provenance IDs;
- no provenance self-reference or dependency cycles;
- calibrated confidence using scale 0..1 and value in [0,1];
- values on a declared 0..1 scale remaining in [0,1], whether calibrated or not;
- tempo-map ordering and positive BPM;
- any future cross-event or maqam-specific rules only after they are specified in the contract.

Validation must be deterministic and side-effect free. It must not normalize pitch, snap notes to a maqam, destroy raw estimates, reorder points, clamp values, or fill missing confidence.

### C. Validation result

Return a collection of diagnostics rather than a single boolean. Each diagnostic should carry:

- stable machine-readable code;
- severity (error initially; warnings can be added later);
- JSON Pointer-like document path;
- concise human-readable message;
- optional related path/ID for cross-reference failures.

Do not make tests depend on exact prose. Tests should assert diagnostic codes and paths.

## 5. Parser/serializer adapter interface

Keep the public boundary independent of any JSON library. A conceptual C++17 interface:

~~~cpp
struct DecodeResult {
    std::optional<UmemDocument> document;
    std::vector<Diagnostic> diagnostics; // syntax + structural diagnostics
};

struct EncodeResult {
    std::optional<std::string> utf8_json;
    std::vector<Diagnostic> diagnostics;
};

class IUmemCodec {
public:
    virtual ~IUmemCodec() = default;
    virtual DecodeResult decode(std::string_view utf8_json) const = 0;
    virtual EncodeResult encode(const UmemDocument& document) const = 0;
};
~~~

The production implementation may use a concrete codec rather than virtual dispatch if dependency injection does not require runtime substitution. The key requirement is the source-level boundary: only the adapter's .cpp files include the selected JSON library.

Recommended service orchestration:

~~~cpp
DecodeResult decoded = codec.decode(bytes);
if (!decoded.document || has_errors(decoded.diagnostics))
    return decode_failure(decoded.diagnostics);

ValidationResult validation = validator.validate(*decoded.document);
if (!validation.ok())
    return semantic_failure(validation.diagnostics);

// Only a validated document crosses into normal application use.
return validated_document(std::move(*decoded.document));
~~~

The exact result/ownership types can be refined during implementation; C++17 means no reliance on std::expected.

## 6. Experimental proof-of-concept and proposed production layout

A deliberately isolated in-memory proof-of-concept has now been added under experiments/umem_core:

- experiments/umem_core/include/hms/experimental/umem.hpp
- experiments/umem_core/src/umem.cpp
- experiments/umem_core/tests/umem_test.cpp

It is an experimental namespace and target only. It does not establish a production API, freeze the v0.2 draft, or include a JSON parser/serializer. Its local Release build and single CTest are documented in UMEM_CPP_EXPERIMENT_2026-11-29.md; the full repository CMake integration and Windows build remain unverified.

The intended production separation remains:

- include/hms/umem/types.hpp — domain types and strong units; no JSON includes.
- include/hms/umem/validation.hpp — validation result and validator interface.
- src/umem/validation.cpp — project-owned semantic invariants.
- include/hms/umem/codec.hpp — parser-independent codec contract.
- src/umem/json/... — JSON-specific decoder/encoder implementation and dependency includes.
- tests/umem_domain_tests.cpp — semantic invariants independent of JSON.
- tests/umem_json_codec_tests.cpp — syntax/structure/encoding behavior.
- tests/umem_round_trip_tests.cpp — semantic-preservation contract tests.

The production UMEM target should be a standalone C++17 library with no dependency on the experimental YIN target. CMake should expose the JSON dependency only to the JSON adapter target, not to the domain target or its public include paths. Do not promote the experimental namespace into production until the UMEM contract review and round-trip gates are complete.

## 7. Round-trip and contract test matrix

Tests must distinguish three separate claims:

1. **Decode correctness:** valid JSON becomes the expected typed document; malformed or structurally invalid JSON is rejected with stable diagnostics.
2. **Semantic correctness:** structurally decodable but relationally invalid documents fail domain validation.
3. **Round-trip preservation:** encode(decode(document)) preserves all contract-defined information.

Required round-trip fixtures include:

- A4 = 0 cents, octave = 1200 cents, quarter-tone = 50 cents;
- negative and positive pitch cents, raw Hz, and MIDI hint as separate fields;
- nanosecond timestamps at signed-int64 boundaries and negative pre-roll values;
- source sample spans with explicit sample rate and source hash/access metadata;
- pitch curves and expression curves with ordered points and linear interpolation;
- confidence metadata including uncalibrated method scores and calibrated probabilities;
- multiple tracks/events and stable IDs;
- provenance source-to-stage chains;
- maqam ID, tonic cents, tuning profile ID, and Strict / Expressive / Raw policy;
- nested arrays and explicit extension values.

For floating-point fields, define field-specific tolerances and reject NaN/Infinity. Integer timestamps, sample indices, IDs, enum tokens, array order, and provenance references must round-trip exactly. JSON object member order is not semantically significant. Tests must not use text equality of serialized JSON as the only round-trip assertion.

Add negative cases for: integer overflow, boolean-as-integer, duplicate IDs, dangling refs, provenance cycles, unordered/out-of-range curves, invalid sample-rate relationships, missing audio source spans, unknown enum tokens, unknown fields outside extensions, malformed UTF-8, excessive nesting, and unsupported schema versions.

## 8. JSON dependency decision gate

nlohmann/json v3.12.0 remains a **candidate only**. Before adoption:

1. Reconfirm the exact upstream tag and MIT license at that tag.
2. Verify downloaded artifact checksum against the official release evidence already recorded in TECHNOLOGY_ASSESSMENT.md.
3. Choose vendoring or package management and document reproducible acquisition.
4. Record third-party notices and an update/security-response policy.
5. Build and test the adapter on the supported Windows and Ubuntu toolchains.
6. Confirm no JSON-library type escapes the adapter boundary.

Do not add the dependency to the core target or use a JSON Schema runtime in the shipped application. The pinned Python JSON Schema package remains CI/test-only.

## 9. Draft-contract issues to resolve before implementation

The current draft has a few implementation-sensitive points that need explicit review:

- The JSON Schema numeric bounds for int64 timestamps are written as large JSON numbers; verify the chosen validator/parser handles exact integer boundaries without double rounding. The C++ decoder must enforce exact signed-int64 limits.
- The draft says unknown optional extensions should be preserved, but only the explicit extensions object is a safe preservation boundary while additionalProperties is false elsewhere. Keep strict behavior until the contract explicitly says otherwise.
- Define whether absent and explicit-null confidence are equivalent or distinct for round-trip purposes.
- Confirm whether empty source/provenance arrays are valid and whether every note must reference at least one provenance record (the current schema requires non-empty provenance_refs).
- Confirm global versus per-container uniqueness rules for IDs.
- Confirm the exact source duration/sample-end rounding rule and ensure C++ uses overflow-safe integer arithmetic.
- Decide whether JSON duplicate object keys are rejected (recommended) or whether the parser's last-key-wins behavior is accepted (not recommended).

## 10. Implementation sequence after review

1. Review and resolve the open contract points above; update the schema and ADR first.
2. Implement parser-independent domain types and semantic validator.
3. Implement the JSON adapter behind the codec boundary after dependency approval.
4. Add decode/encode tests and round-trip fixtures.
5. Run the full Python and C++ suites on actual Windows and Ubuntu runners.
6. Only then consider freezing the UMEM v0 contract and integrating it with the first audio-derived trajectory.

## 11. Status boundary

This document is an architecture proposal committed for review. It does not mean a C++ UMEM model, validator, JSON adapter, round-trip tests, or dependency has been implemented, built, or tested. UMEM v0.2 remains a draft.
