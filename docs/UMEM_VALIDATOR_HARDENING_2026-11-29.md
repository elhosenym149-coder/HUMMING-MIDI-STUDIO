# UMEM Draft Validator Hardening — 2026-11-29

**Status:** Source changes and regression tests committed to the review branch; execution is pending.  
**Scope:** Defensive handling of malformed provenance input and graph traversal depth.

## Findings

A source review of tools/validate_umem_draft.py found three issues in the provenance graph validation path:

1. The first validation pass correctly reported input_refs values that were not arrays, but the subsequent graph-building comprehension attempted to iterate those same values. A null or integer input_refs could therefore raise TypeError instead of returning the validator's diagnostic list.
2. Provenance cycle detection used recursive depth-first traversal. A valid but sufficiently deep acyclic chain could exceed Python's recursion limit and raise RecursionError.
3. input_refs uses untyped string IDs that may resolve to either a source or a provenance record. The validator independently checked uniqueness within each collection, so the same ID could exist in both namespaces and make a reference ambiguous.

## Changes

- Graph construction now skips malformed input_refs after the first pass has reported the structural error.
- Cycle detection now uses iterative three-colour depth-first traversal, avoiding Python call-stack growth.
- The validator now reports collisions between source IDs and provenance IDs.
- Added regression tests for null/integer input_refs, cross-namespace ID collisions, and a 1,100-node chain ordered to exercise worst-case traversal depth.

## Verification boundary

- The source and test changes are present on branch fix/umem-provenance-validator-robustness.
- A focused local Python check of the changed graph algorithm passed for malformed null/integer inputs, a 1,100-node reverse-ordered chain, a cycle, and a source/provenance ID collision. This exercised an isolated reproduction of the changed graph logic, not the repository module or unittest suite.
- GitHub Actions execution has not yet been verified for this branch; the commit currently has no reported workflow run/status.
- No claim is made that the repository Python test suite passes until the actual tests run on an execution environment.
- This is a hardening change to the Python reference validator only. It does not implement the production C++ UMEM validator and does not freeze UMEM v0.2.
