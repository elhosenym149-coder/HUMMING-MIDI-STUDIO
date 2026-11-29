# UMEM Draft Validator Hardening — 2026-11-29

**Status:** Source changes and regression tests committed to the review branch; CI run 208 passed on Windows and Ubuntu.  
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
- CI run 208 executed the repository tests on both Windows and Ubuntu; the full Python suite passed 86/86 on each platform, including malformed null/integer inputs, a 1,100-node chain, cycle detection, and source/provenance ID collision.
- The pinned Draft 2020-12 validator ran in CI run 208. Exact int64 endpoints were accepted and overflow/underflow cases were rejected by repository tests on both platforms.
- GitHub Actions run 208 (46211512539) completed successfully for the PR #5 head: Windows and Ubuntu CMake builds passed, CTest passed 3/3 on each platform, and Python unittest passed 86/86 on each platform.
- This is consistent with the repository's previously documented pre-runner dispatch failure, but the exact runner/account root cause remains unconfirmed.
- The verification is limited to the exact CI commit and synthetic/schema test scope; it does not prove human-humming accuracy or production readiness.
- This is a hardening change to the Python reference validator only. It does not implement the production C++ UMEM validator and does not freeze UMEM v0.2.
