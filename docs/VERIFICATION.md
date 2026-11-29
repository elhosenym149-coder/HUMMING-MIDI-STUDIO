# HMS — Verification & QA Policy

**Current state:** An isolated experimental YIN + PCM16 WAV-to-pitch pipeline exists and passes synthetic CI tests on Windows and Ubuntu. The production HMS engine is not implemented.

## Status vocabulary
- **Proposed:** described, not sufficiently researched.
- **Researched:** options/evidence reviewed; no implementation implied.
- **Implemented:** code exists in this repository.
- **Built:** reproducible build completed in a recorded environment.
- **Tested:** defined procedure ran and results were recorded.
- **Verified:** acceptance criteria passed with sufficient evidence for the stated scope.

Never infer one status from another. Verification is always scoped to the exact artifact, test, and environment.

## Current evidence matrix

| Area | Status | Evidence / boundary |
|---|---|---|
| C++17 / CMake toolchain | Built + tested | Windows and Ubuntu CI pass |
| C++17 runtime contract | Tested | CTest contract passes on both CI platforms |
| Synthetic WAV generator | Tested | Repeated generation produces identical files and SHA-256 manifest |
| Frame-level evaluation harness | Tested on synthetic fixtures | Latest mainline CI run 234 passed on Windows and Ubuntu, including microtonal fixtures and frame-aligned ground truth |
| Experimental YIN estimator | Built + tested | 220 Hz, 440 Hz, harmonic-rich 220 Hz, silence, and noise fixtures |
| Experimental WAV reader | Tested | Mono PCM16 WAV accepted; malformed RIFF/WAVE, stereo PCM16, and mono PCM8 rejected |
| Experimental pitch trajectory JSON | Tested | Stable tone, ascending glide, and vibrato trajectories retain frame timestamps, raw Hz, and continuous cents; silence/noise remain unvoiced |
| Experimental note hypotheses | Tested | Two-note separated phrase yields two hypotheses; glide/vibrato remain one expressive hypothesis; silence yields none |
| Experimental MIDI projection | Tested | Two-note synthetic phrase exported to MIDI 1.0 Type 0; independent parser verifies keys, timing, note pairs, and projection-loss report on Windows/Ubuntu |
| Real human humming | Not tested | No consented/annotated human corpus available |
| pYIN / CREPE comparison | Tested on synthetic fixtures | pYIN 1.0.1 and CREPE ONNX tiny passed fresh mainline research workflow run 19; quarter-tone and continuous +100-cent glide fixtures included; no human corpus |
| UMEM v0.2 draft schema/reference validator | Tested on Windows and Ubuntu | PR #5 merged; CI run 211 passed 86/86 Python tests per platform, including Draft 2020-12 schema validation; draft only, not frozen |
| C++ UMEM extension graph validation | Built + tested | PR #10 merged; fresh-main CI run 233 passed CMake build, CTest, Python and synthetic tool suite on Windows and Ubuntu |
| UMEM production contract | Proposed | v0.2 semantics draft; not frozen or implemented |
| Note segmentation / MIDI export | Not implemented | No production event inference or MIDI writer |
| Live performance / latency | Not implemented or measured | No live capture path |
| FL Studio integration | Not tested | No plugin/DAW adapter exists |

**Latest mainline verification — 2026-11-29:** PR #5 merged the Python/schema validator hardening (run 211, Windows and Ubuntu; 86/86 Python tests per platform). PR #10 merged the iterative C++ UMEM extension-graph hardening on top of the C++ core already present on main (run 233, Windows and Ubuntu; CMake build, CTest, Python and synthetic tool checks passed): https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46220806751

**Latest mainline microtonal verification:** PR #11 merged quarter-tone A4 +50-cent and continuous 220 Hz +100-cent glide fixtures, frame-aligned ground truth, C++ YIN checks, and pYIN/CREPE research comparison. Toolchain run 234 passed on Windows and Ubuntu, including CMake build, CTest, fixture generation, WAV-to-pitch, synthetic pitch evaluation, and MIDI projection: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46220950170 . Research workflow run 19 passed both pYIN 1.0.1 and CREPE ONNX tiny: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46220950163

**UMEM semantic review and validator hardening:** The draft requires at least one track, validates provenance input references against source/provenance records, rejects self-reference and dependency cycles, and requires complete confidence metadata. Values declared on a 0..1 scale are range-checked, and calibrated probabilities must use that scale in semantic and JSON Schema validation. Malformed provenance references are excluded from graph construction after structural diagnostics; provenance cycle detection uses iterative traversal; source/provenance ID collisions are rejected; malformed entries and invalid IDs are diagnosed. JSON Schema int64 bounds use exact decimal endpoints (-9223372036854775808 through 9223372036854775807). The full Python suite passed 86/86 on Windows and Ubuntu in PR #5 CI run 211.

**C++ UMEM extension hardening:** The experimental C++ core now uses iterative extension graph traversal. Cycles, null extension pointers, and non-finite extension numbers are rejected with path-aware diagnostics; shared acyclic values remain valid. Regression coverage includes deep nesting, zero-duration source spans, and overflow-safe sample-bound arithmetic. This remains an experimental in-memory model; there is no JSON codec or production API.

**Microtonal synthetic validation:** The stable A4 +50-cent fixture and continuous +100-cent glide are deterministic synthetic signals. The fresh research run 19 evaluated pYIN 1.0.1 and CREPE ONNX tiny; their results are recorded in `docs/MICROTONAL_SYNTHETIC_VALIDATION_2026-11-29.md`. Different frame grids/sample rates mean these figures are exploratory, not a strict benchmark. No estimator has been selected for production.

**YIN configuration hardening:** The experimental estimator rejects non-finite configuration values and guards calculated lag bounds before integer conversion; regression cases are included in the Windows/Ubuntu C++ tests.

**Historical CI dispatch incident:** Runs 169–181 are retained in [CI runner dispatch incident record](CI_RUNNER_DISPATCH_INCIDENT_2026-11-28.md). The issue is resolved for the current mainline: PR #5 run 211, PR #10 run 233, and PR #11 run 234 completed successfully on Windows and Ubuntu. Historical failed runs do not describe current verification status.

**Remaining verification gaps:** No consented/annotated human humming corpus has been evaluated. Real voice accuracy, noisy-room robustness, octave transitions in human performances, production MIDI event inference/export, pitch-bend/MPE transport, live latency, and FL Studio integration remain unverified. UMEM v0.2 remains a draft and no JSON codec dependency has been adopted.
## Test layers
1. Unit tests: pitch conversion, time mapping, event construction, maqam interval logic.
2. Signal tests: synthetic tones, glides, vibrato, noise, silence, harmonics, clipping.
3. Corpus tests: annotated real humming/vocal recordings under documented conditions.
4. Musical tests: maqam/tonic interpretation reviewed against curated examples.
5. MIDI tests: event timing, note lengths, pitch bends, channels, metadata.
6. Real-time tests: latency distribution, underruns, CPU/memory, long-run stability, overload recovery.
7. Host tests: actual installation and operation in FL Studio.
8. Regression tests: representative recordings and expected tolerances.

## Minimum evidence record
Include commit SHA, build/version, OS and hardware, audio device/sample rate/buffer, fixture provenance, exact procedure, expected threshold, actual result/logs/artifacts, limitations, and reviewer.

## Metrics to define
Pitch error in cents, note-level accuracy, voicing precision/recall, confidence calibration, onset/offset error, segmentation accuracy, expressive trajectory preservation, maqam interpretation accuracy, MIDI correctness, and live latency percentiles/dropped blocks.

Set thresholds from requirements and baseline experiments; do not invent them before measurement.

Synthetic signals do not replace real humming across voices, registers, articulation styles, rooms, microphones, and noise conditions. CI success alone does not establish DAW compatibility.

## Verification statement
The experimental pipeline is a research baseline, not a production feature. No real-humming transcription accuracy, production MIDI export, latency, audio quality, or FL Studio compatibility is claimed.
