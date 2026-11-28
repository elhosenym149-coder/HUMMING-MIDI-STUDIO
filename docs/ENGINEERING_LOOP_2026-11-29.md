# HMS Engineering Loop — 2026-11-29

**Scope:** UMEM v0.2 draft semantic review, provenance lineage, calibrated confidence constraints, and schema consistency audit.  
**Repository:** `elhosenym149-coder/HUMMING-MIDI-STUDIO`  
**Status:** Source and draft-contract changes committed to `main`; Python/C++ execution remains pending because GitHub Actions jobs are still failing before runner assignment.

## 1. Findings and changes

1. The draft allowed an empty `tracks` array despite the contract describing one or more tracks. The JSON Schema now declares `minItems: 1`, and the semantic reference validator rejects documents without tracks.
2. Confidence metadata already declared a `calibrated_probability` flag, but neither schema nor semantic validation required a calibrated value to use the `0..1` scale and remain within `[0, 1]`. Both validation layers now enforce that condition, and any confidence value declared on a `0..1` scale is range-checked even when it is not calibrated. The semantic validator also checks the complete confidence metadata shape: kind, finite value, non-empty scale, method, method version, and boolean calibration flag.
3. Provenance `input_refs` were type-checked but not resolved. The draft semantic validator now accepts references to known source records or other provenance records, rejects dangling IDs and self-reference, and detects cycles in the provenance dependency graph.
4. Added positive and negative tests for empty tracks, calibrated probability constraints, provenance-to-provenance chaining, dangling input references, and cyclic lineage.
5. Added proposed ADR-0012 to the decision log. It is explicitly proposed for review and does not freeze UMEM v0.2.

## 2. Static consistency audit

The following checks were performed against the current GitHub file contents:
- Schema and example both parse as JSON.
- All local JSON Schema `$defs` references resolve.
- Schema version and example version agree (`0.2-draft`).
- The schema requires at least one track.
- The schema enforces numeric bounds for any declared `0..1` confidence scale and requires calibrated probabilities to use that scale.
- The example remains compatible with the revised confidence rule.
- The semantic validator contains provenance cycle and calibrated-confidence checks.

These are source/structure checks only. They are not a substitute for executing Draft 2020-12 validation or the Python unit tests.

## 3. Test inventory

The repository currently contains **74 Python test methods** across the seven `tests/test_*.py` modules. This is a static inventory count, not a passing-test count.

## 4. Verification boundary

- UMEM v0.2 remains a review draft; no contract freeze.
- The Python semantic validator is a reference/test oracle, not the production C++ validator.
- No production JSON parser/serializer dependency has been adopted.
- The expanded Python suite has not been executed on the latest commit.
- The C++ YIN numeric-guard changes have not been freshly compiled or tested.
- No real humming corpus, measured humming accuracy, live latency, production MIDI, or FL Studio compatibility is claimed.

## 5. Next engineering actions

1. Obtain the actual GitHub Actions check annotation / runner-dispatch diagnostic and resolve the service/account-level execution blocker without repeated blind workflow runs.
2. Execute the full pinned Python suite and C++ build/CTest on Windows and Ubuntu through a genuine runner.
3. Add UMEM round-trip tests once the serialization boundary and stable field semantics have been reviewed.
4. Conduct formal review of ADR-0008 / proposed ADR-0012 before any schema freeze.
5. Keep the C++ production UMEM validator strategy open; compare a dependency-free domain validator with a narrowly scoped JSON parser adapter after license and packaging review.
