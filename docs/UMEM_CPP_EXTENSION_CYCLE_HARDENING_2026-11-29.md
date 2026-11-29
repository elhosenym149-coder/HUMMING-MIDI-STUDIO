# C++ UMEM Extension-Value Graph Hardening — 2026-11-29

**Status:** Implemented in the experimental C++ UMEM target; focused isolated algorithm check passed; repository CMake/CTest remains unexecuted.  
**Scope:** Prevent unbounded recursion and cycles in the JSON-library-neutral extension value tree.

## Finding

The experimental UMEM model represents recursive extension objects as `map<string, shared_ptr<ExtensionValue>>`. This is convenient for a recursive C++17 value type, but it means the in-memory structure is technically a pointer graph, not automatically a tree. A caller can construct a shared_ptr cycle (including a self-reference). The previous validator recursively descended into arrays and objects without tracking active nodes, so a cyclic extension could recurse indefinitely and overflow the process stack. Deep but acyclic extension nesting also consumed the C++ call stack.

The previous implementation also reported extension pointer errors using the provenance diagnostic code, which obscured the failing domain.

## Changes

- Added a dedicated `InvalidExtension` diagnostic code.
- Replaced recursive extension traversal with iterative depth-first traversal using explicit stack frames.
- Track active and completed node addresses:
  - an edge to an active node is a cycle and is rejected;
  - an already completed node is a shared acyclic subvalue and is accepted without repeated traversal.
- Preserve path-aware diagnostics for nested arrays and objects.
- Reject null shared pointers in extension objects.
- Keep non-finite floating-point extension values invalid.
- Added C++ regression cases for null extension pointers, a self-referential shared_ptr object, non-finite extension numbers, shared acyclic subvalues, and 2,000 nested extension objects. The test explicitly breaks its constructed cycles after validation to avoid retaining test-owned memory leaks.
- Added boundary cases for zero-duration source spans and saturated sample-bound arithmetic using maximum signed duration and maximum unsigned sample rate.

## Focused local check

An isolated C++17 harness containing the same iterative traversal algorithm was compiled and executed with:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror /tmp/hms_extension_guard_check.cpp -o /tmp/hms_extension_guard_check
/tmp/hms_extension_guard_check
```

Result: `isolated C++17 extension guard checks passed`.

This is a focused compile/run of an isolated reproduction, not a build of the repository's actual `hms_umem_experiment` target. Separately, the sample-bound conversion algorithm was checked in an isolated C++ harness against an unsigned-128-bit arithmetic oracle for 1,000,000 deterministic randomized input pairs plus edge cases; all comparisons passed. That check does not execute the repository function or replace its CTest case. The complete repository CMake/CTest suite remains unexecuted because the available hosted GitHub Actions jobs fail before runner assignment. No full build or test pass is claimed.

## Architectural boundary

This remains inside `experiments/umem_core`. It does not freeze UMEM v0.2, create a production API, add a JSON parser, or adopt a third-party dependency.
