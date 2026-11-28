# HMS — UMEM v0.2 Draft Schema

**Status:** Review artifact only. The schema is not frozen, adopted, or connected to production code.

## Files
- JSON Schema: `schemas/umem-v0.2-draft.schema.json`
- Illustrative document: `examples/umem-v0.2-draft.example.json`
- Semantic design rationale: `UMEM_CONTRACT_DECISIONS.md`

## What the draft encodes
- Versioned document envelope and signed-int64 integer nanosecond timebase. The review schema now encodes signed-int64 bounds for event/curve/tempo timestamps and non-negative signed-int64 sample indices/source durations.
- Source metadata and audio sample-rate/channel information.
- Tracks and committed monophonic note events.
- Continuous cents relative to A4, optional raw Hz and MIDI key hint.
- Confidence metadata that distinguishes method score from calibrated probability.
- Source sample spans for audio-derived events.
- Note-owned pitch curves and expression curves with linear interpolation.
- Provenance records and optional maqam/tuning interpretation metadata.

## Semantic checks not expressible by this JSON Schema alone
A domain validator must additionally check:
1. `start_ns < end_ns` for every note.
2. Source and provenance references resolve to existing IDs.
3. Source sample spans have `start_sample < end_sample` and fit the referenced source; the current proposal uses floor-truncated nanosecond source duration and a ceiling conversion back to the maximum exclusive sample index.
4. Curve point times are strictly increasing and lie within the owning event.
5. Track/event IDs are unique in their defined scopes.
6. Confidence values declare kind, scale, method, method version, and calibration state; values declared on a 0..1 scale must lie within [0, 1], and calibrated probabilities must use that scale.
7. Pitch values and optional frequency observations are finite and physically valid.
8. Unknown optional extensions are preserved safely, while unknown required schema versions are rejected.

## Deliberate omissions
- Analysis hypotheses/candidate graphs are outside the committed editable UMEM document.
- Polyphonic voice graphs, MPE routing, MIDI projection, drawing gestures, and full maqam modulation graphs are deferred extensions.
- The schema does not dictate a DAW or plugin SDK.

## Current smoke-test coverage
- `tools/validate_umem_draft.py` provides a dependency-free reference semantic validator for the draft document.
- The reference validator now requires at least one track, resolves provenance inputs against source or provenance IDs, rejects provenance self-reference/cycles, and validates complete confidence metadata including calibrated probability bounds.
- `tests/test_umem_validator.py` covers the example and negative cases for invalid note duration, missing audio source spans, dangling provenance, out-of-range pitch curves, invalid confidence values, malformed IDs/types, signed-int64 boundaries, tempo-map ordering/BPM, provenance metadata, and numeric overflow.
- `tests/test_umem_draft.py` parses the schema/example and checks local `$defs` reference integrity. `tests/test_umem_json_schema.py` uses a pinned, hash-verified Draft 2020-12 validator in CI to check the schema itself, the example document, and representative invalid documents.
- It checks the schema identifier/version, required document envelope fields, source/provenance reference resolution, event time ordering, source sample-span ordering, and pitch-curve time ordering.
- The reference validator is a test oracle, not the production C++ validator and not a complete JSON Schema implementation. Its semantic checks now cover tempo-map validity/order, provenance metadata shape, event origin/confidence, pitch-curve frequency/confidence, expression-curve metadata, malformed IDs/types, signed-int64 boundaries, and extreme numeric values. New negative tests were added; their CI execution is pending. Full JSON Schema validation is now implemented in the CI test suite, but it has not yet executed successfully on the latest commit. Formal contract review and round-trip tests remain required before freeze.

## Review gate
The schema must be reviewed against the requirements and the first audio-derived trajectory. Any changes require an ADR update and corresponding positive/negative tests. Do not freeze application interfaces against this draft.
