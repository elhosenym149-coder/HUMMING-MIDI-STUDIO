# HMS — C++17 Toolchain & Experimental Pipeline CI

**Status:** Windows and Ubuntu CI passed, including the full synthetic WAV-to-pitch and trajectory checks. The workflow prints CMake version and configured compiler identity/version.  
**Purpose:** Verify the native C++17/CMake build path and the isolated synthetic pitch-analysis experiment before production engine work.

## Trigger policy
The full two-platform workflow now runs on pull requests and manual dispatch, rather than every push to `main`. This avoids burning private-repository Actions minutes during multi-file documentation updates. The last fully successful end-to-end run is recorded below; the latest expanded evaluator tests require a manual/PR rerun.

## Expanded evaluator integration (2026-11-28)
- Added frame-aligned synthetic annotations and a Python evaluation harness for voicing and pitch metrics.
- Hardened validation for signed-int64 nanosecond timestamps, strictly increasing frame order, boolean voicing flags, finite positive F0 on voiced frames, and null F0 on unvoiced frames.
- Added negative-input tests for duplicate/out-of-order timestamps and malformed voicing/frequency values.
- CI installs the hash-pinned test-only Draft 2020-12 validator set, runs `pip check` and records `pip freeze`, compile-checks all Python files in tools/ and tests/, and runs full schema/example validation during unit-test discovery.
- The latest evaluator, UMEM validator, timestamp metadata, and expanded negative-test changes are committed but have **not yet passed a fresh Windows/Ubuntu CI run**. The previous successful run below predates these changes.

## Scope
- CMake 3.20 or newer.
- C++17 required, compiler extensions disabled.
- Windows x64 and Ubuntu GitHub-hosted runners.
- Strict baseline warnings.
- C++ compile/runtime contract test.
- Experimental YIN baseline unit tests.
- Experimental mono PCM16 WAV reader and diagnostic CLI.
- Deterministic synthetic fixture generation and SHA-256 manifest test.
- End-to-end tests for 220 Hz, 440 Hz, harmonic-rich tone, silence, glide, and vibrato.
- Trajectory JSON checks for timestamp order and continuous pitch preservation. Trajectories now record estimator identity/parameters, fixture ID, frame-start timestamp, and the nominal window-center pitch-reference timestamp. Synthetic annotation CSVs now carry sidecar metadata with fixture/annotation hashes and explicit frame-anchor versus pitch-reference conventions.
- Explicit rejection tests for malformed WAV, stereo PCM16, and mono PCM8.

## What this proves
A passing run proves that the configured runners can configure, compile, link, execute the C++ tests, generate deterministic fixtures, and run the experimental WAV-to-pitch checks. It does not prove human humming accuracy, production audio quality, UMEM correctness, MIDI output, real-time performance, or DAW compatibility.

## CI evidence
- Successful full run, including seeded-noise WAV rejection, note hypothesis segmentation, MIDI projection, and UMEM draft tests: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46179218283
- Windows x64: configure, build, CTest, fixture generation, reproducibility test, WAV-to-pitch tests — passed.
- Ubuntu: same test sequence — passed.

## Toolchain record (successful run 102)

| Runner | OS image | Compiler | CMake | Python |
|---|---|---|---|---|
| Ubuntu | Ubuntu 26.04.1 LTS / ubuntu-26.04 | GNU 15.2.0 | 4.5.1 | 3.12.16 |
| Windows | Windows Server 2025 / windows-2025-vs2026 | MSVC 19.52.37029.0 | 4.5.0 | 3.12.10 |

The workflow prints:
- CMake version.
- C++ compiler ID, version, and compiler path from CMake configuration.
- Build and test results for each runner.

The exact runner-provided version output is retained in the GitHub Actions logs for the successful run.

## Latest expanded-evaluator CI attempt
- Temporary validation PR #1 produced [workflow run 169](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46180460880); retrying failed jobs produced the same result. A second temporary validation PR (#2) produced [run 170](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46180824601). A third full-suite validation PR (#3), including the hash-pinned schema validator, produced [run 171](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46185243401). All three runs created Windows and Ubuntu jobs, but each job completed in roughly 1–2 seconds with `steps: []`, `runner_id: 0`, and no runner assignment. All three PRs were closed without merging.
- This confirms the jobs failed before any workflow step executed. The available evidence does not identify the underlying cause; do not label this a code/test failure or infer a GitHub outage. The expanded evaluator, UMEM semantic-validator, annotation-metadata, and trajectory changes remain cross-platform-CI-pending.

## Scope guard
This remains a toolchain and experimental-research verification workflow. It is not the production HMS application, production audio engine, MIDI exporter, or final repository architecture.
