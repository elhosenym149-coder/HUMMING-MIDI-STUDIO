# UMEM C++ Domain Prototype — 2026-11-29

**Status:** Experimental C++17 in-memory model and semantic validator implemented; isolated Release build and CTest passed. Not production UMEM, not a JSON codec, and not a frozen contract.

## Implemented scope

The isolated prototype is located at:

- experiments/umem_core/include/hms/experimental/umem.hpp
- experiments/umem_core/src/umem.cpp
- experiments/umem_core/tests/umem_test.cpp

CMake now declares a separate hms_umem_experiment library and hms_umem_experiment_test target. The experiment has no dependency on the YIN target, JUCE, a DAW SDK, or a JSON library.

The in-memory model covers the current draft's core fields:
- signed nanosecond timeline values and explicit timebase origin;
- source metadata, sample spans, content hash, and access policy;
- ordered tracks and note events;
- continuous cents relative to A4, optional raw Hz and MIDI key hint;
- confidence metadata and calibrated-probability rules;
- note-owned pitch and expression curves;
- tempo map and interpretation fields;
- provenance records and a JSON-library-neutral recursive extension value.

The validator currently checks envelope shape, non-empty/unique IDs, source/provenance namespace collisions, provenance reference resolution and cycles, source sample spans and sample-rate agreement, exact ceil-based duration-to-exclusive-sample bounds, note timing, finite pitch/frequency values, confidence constraints, curve ordering/ranges, tempo ordering, interpretation policy, and finite extension numbers.

## Local build evidence

A temporary isolated CMake project was created with the same prototype source, header, and test files. It was configured and built in Release mode using:

- GNU C++ 14.2.0
- CMake 3.31.6
- C++17
- Linux container environment

Commands:

~~~sh
cmake -S /tmp/hms-umem -B /tmp/hms-umem/build-release -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/hms-umem/build-release --parallel
ctest --test-dir /tmp/hms-umem/build-release --output-on-failure
~~~

Result: 1/1 CTest passed. The test executable uses explicit REQUIRE checks rather than assert, so its checks remain active in Release builds.

A second CMake integration harness used the repository CMakeLists structure and the exact new UMEM target/test declarations. Unrelated pre-existing YIN/toolchain source files were stubbed only to allow CMake generation; the UMEM library and test target themselves used the actual prototype files. The UMEM target built and its registered CTest passed (1/1). This verifies the new target wiring and CMake syntax, but is not a full repository build.

Covered cases include a valid draft document, preserving a 50-cent pitch offset in memory, confidence range rejection, dangling source rejection, provenance cycle rejection, source/provenance ID collision, unordered curve rejection, duplicate tempo timestamp rejection, the fractional-duration sample boundary (44,101 accepted; 44,102 rejected), and a 5,000-node provenance chain.

## Verification limits

- This was an isolated build of the prototype, not a full checkout/build of the HMS repository.
- The repository CMake integration has not yet been configured or built as a whole.
- No MSVC/Windows build has run.
- No JSON parser or serializer exists; there is no JSON round-trip test yet.
- No Draft 2020-12 schema integration, real audio, MIDI export, live processing, or FL Studio integration is claimed.
- The prototype is explicitly under the experimental namespace and path. Do not use it as a frozen production API.

## Next steps

1. Review the model against the UMEM v0.2 draft and resolve the remaining contract questions.
2. Add an independent JSON codec adapter only after the parser dependency and exact integer behavior are approved.
3. Add encode/decode round-trip tests for maqam metadata, microtonal pitch, curves, provenance, and extension values.
4. Build the integrated repository target on Windows and Ubuntu once hosted-runner dispatch is available.
