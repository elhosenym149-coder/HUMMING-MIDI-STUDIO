# HMS — UMEM Python/C++ Review-Branch Reconciliation

**Status:** Integrated candidate on a review branch; not merged and not a frozen contract.

## Why this branch exists

PR #5 contains the Python UMEM draft validator, schema-shape correction, exact int64 limits, and cross-platform schema/unit-test evidence. PR #7 contains the experimental C++ UMEM domain model and extension-graph safety hardening. They were developed from different base commits and both modify shared UMEM/schema/verification surfaces.

This branch is stacked on PR #5 and imports the C++ core plus the hardening changes from PR #7 so the combined state can be built and tested as one candidate without merging either original PR.

## Reconciliation choices

- Keep PR #5's Python validator, schema, example, tests, and exact signed-int64 decimal endpoints as the combined review baseline.
- Import the current main-branch CMake configuration so the experimental C++ UMEM target is built and tested.
- Import PR #7's current C++ UMEM header, implementation, and tests, including iterative extension DFS, cycle rejection, shared acyclic values, null-pointer diagnostics, non-finite extension rejection, and sample-span boundary tests.
- Keep the codec-boundary and extension-hardening documents as design/evidence notes.
- Do not import PR #7's older copies of the Python validator tests, schema, or verification report over PR #5's newer versions.
- Keep UMEM v0.2 draft-only. No ADR is accepted, no schema freeze occurs, and no JSON parser/serializer dependency is adopted.

## Required verification

The combined branch must pass:
1. Windows and Ubuntu CMake configure/build.
2. CTest, including the C++ UMEM experimental domain target.
3. The complete Python test suite and Draft 2020-12 schema validation.
4. Synthetic WAV-to-pitch, frame-level evaluation, and MIDI projection checks.

Passing this branch would verify the combined experimental implementation only. It would not establish production codec round-trips, real-human humming accuracy, live latency, MIDI microtonal transport, or FL Studio compatibility.

## Merge policy

This branch is a reconciliation proposal for review. PR #5 and PR #7 remain open and unmerged until the combined diff and CI results have been reviewed. PR #8 remains separately stacked on PR #5 for microtonal synthetic coverage.
