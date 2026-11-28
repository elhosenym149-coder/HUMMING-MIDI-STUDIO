# HMS — C++17 Toolchain Spike

**Status:** Windows and Ubuntu CI passed, including the latest full experimental WAV-to-pitch run. The workflow prints CMake version and configured compiler identity/version.  
**Purpose:** Verify a minimal compiler/CMake/CTest path before production engine code is introduced.

## Scope
- CMake 3.20 or newer.
- C++17 required, compiler extensions disabled.
- Windows x64 and Ubuntu GitHub-hosted runners.
- Strict baseline warnings.
- One compile/runtime contract test.
- GitHub Actions workflow on push, pull request, and manual dispatch.

## What this proves
A passing run proves only that the configured runner can configure, compile, link, and execute the minimal C++17 test. It does not prove audio I/O, DSP correctness, UMEM behavior, MIDI output, real-time performance, or DAW compatibility.

## Initial CI evidence
- Successful GitHub Actions run: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46177709000
- Windows x64: configure, build, CTest, Python fixture reproducibility test — passed.
- Ubuntu: configure, build, CTest, Python fixture reproducibility test — passed.
- This validates the minimal toolchain and fixture test path only.

## Evidence to record
For each OS: workflow run URL/ID, runner image, compiler identity/version, CMake version, configure/build logs, CTest result, and commit SHA.

## Exit criteria
- Both Windows and Ubuntu jobs pass.
- Compiler and CMake versions are recorded.
- No warning policy exceptions are silently introduced.
- Any platform-specific failure is documented before choosing the supported platform matrix.

## Scope guard
This is a toolchain spike only. It is not the production HMS application, audio engine, or final repository architecture.
