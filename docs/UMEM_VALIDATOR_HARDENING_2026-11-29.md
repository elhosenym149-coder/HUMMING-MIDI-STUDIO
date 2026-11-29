# UMEM Draft Validator Hardening — 2026-11-29

**Status:** Source changes and regression tests committed to the review branch; execution is pending.  
**Scope:** Defensive handling of malformed provenance input and graph traversal depth.

## Findings

A source review of tools/validate_umem_draft.py found three issues in the provenance graph validation path:

1. The first validation pass correctly reported input_refs values that were not arrays, but the subsequent graph-building comprehension attempted to iterate those same values. A null or integer input_refs could therefore raise TypeError instead of returning the validator's diagnostic list.
2. Provenance cycle detection used recursive depth-first traversal. A valid but sufficiently deep acyclic chain could exceed Python's recursion limit and raise RecursionError.
3. input_refs uses untyped string IDs that may resolve to either a source or a provenance record. The validator independently checked uniqueness within each collection, so the same ID could exist in both namespaces and make a reference ambiguous.
4. The JSON Schema represented signed-int64 bounds as 9223372036854776000 / -9223372036854776000. Those rounded bounds admitted values just outside the true int64 range, including 2^63, despite an existing overflow regression test.

## Changes

- Graph construction now skips malformed input_refs after the first pass has reported the structural error, and excludes provenance records with invalid/empty IDs from graph traversal.
- Cycle detection now uses iterative three-colour depth-first traversal, avoiding Python call-stack growth.
- The validator now reports collisions between source IDs and provenance IDs.
- The schema now uses exact signed-int64 decimal bounds: -9223372036854775808 through 9223372036854775807 for timestamps, sample indices, and source duration.
- Added regression tests for null/integer input_refs, malformed array members, empty provenance IDs, cross-namespace ID collisions, and a 1,100-node chain ordered to exercise worst-case traversal depth. Added schema tests for both timestamp overflow directions, valid int64 endpoints, sample-index overflow, and source-duration overflow.

## Verification boundary

- The source and test changes are present on branch fix/umem-provenance-validator-robustness. The current static inventory is 83 test methods across seven Python test modules; this is not a passing result.
- A focused local Python check of an isolated reproduction of the graph algorithm passed for malformed null/integer inputs, a 1,100-node reverse-ordered chain, a cycle, and a source/provenance ID collision.
- A focused local Draft 2020-12 validator check passed for exact int64 minimum/maximum acceptance and one-beyond-boundary rejection. These checks exercised isolated reproductions of the changed logic, not the repository module or full unittest suite.
- GitHub Actions run 181 (46204450306) was created for this PR. Both Windows and Ubuntu jobs failed with empty step lists; fetching either job log returned BlobNotFound. No checkout, build, or test step is evidenced as executed.
- This is consistent with the repository's previously documented pre-runner dispatch failure, but the exact runner/account root cause remains unconfirmed.
- No claim is made that the repository Python test suite passes until the actual tests run on an execution environment.
- This is a hardening change to the Python reference validator only. It does not implement the production C++ UMEM validator and does not freeze UMEM v0.2.
