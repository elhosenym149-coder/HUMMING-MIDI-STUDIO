# HMS Engineering Loop — 2026-11-29

**Scope:** UMEM v0.2 draft semantic review, provenance lineage, calibrated confidence constraints, and schema consistency audit.  
**Repository:** `elhosenym149-coder/HUMMING-MIDI-STUDIO`  
**Status:** PR #5 head `9625e4277181559849adf47a855b0c5e063aea44` passed CI run 225 on Windows and Ubuntu. PR #7's separate C++ extension hardening head passed CI run 213 on both platforms.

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

These are source/structure checks only. Separately, PR #5 CI run 225 executed Draft 2020-12 schema validation and all 86 Python tests successfully on Windows and Ubuntu.

## 3. Test inventory

The repository currently contains **86 Python test methods** across the seven `tests/test_*.py` modules. CI run 223 executed all 86 successfully on both Windows and Ubuntu.

## 4. Verification boundary

- UMEM v0.2 remains a review draft; no contract freeze.
- The Python semantic validator is a reference/test oracle, not the production C++ validator.
- No production JSON parser/serializer dependency has been adopted.
- CI run 223 executed the 86-test Python suite successfully on Windows and Ubuntu for the recorded PR #5 head SHA.
- CMake build and CTest (3/3) passed on Windows and Ubuntu in CI run 223.
- No real humming corpus, measured humming accuracy, live latency, production MIDI, or FL Studio compatibility is claimed.

## 5. Next engineering actions

1. Complete formal review of ADR-0008, proposed ADR-0012, and proposed ADR-0014; keep UMEM v0.2 explicitly draft until the decisions are accepted.
2. After contract approval, select and license-review a JSON adapter, then implement a real C++ encode/decode round-trip including microtonal values and provenance.
3. Use the consent template and capture protocol to collect a small adult-only, explicitly consented humming pilot; keep raw audio out of Git and CI artifacts.
4. Evaluate YIN, pYIN 1.0.1, and CREPE on the same annotated human clips with matched sample rate, frame grid, and timestamp conventions; include quarter-tone, vibrato, breathy, and noisy cases.
5. Only after offline accuracy evidence, implement production note segmentation/MIDI export, then live latency and FL Studio host validation.
