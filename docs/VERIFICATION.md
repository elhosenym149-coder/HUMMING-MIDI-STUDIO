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
| Frame-level evaluation harness | Tested on synthetic fixtures | Reports voicing precision/recall/F1, cents error, gross/octave errors, and unmatched frames; PR #5 CI run 223 passed on Windows and Ubuntu |
| Experimental YIN estimator | Built + tested | 220 Hz, 440 Hz, harmonic-rich 220 Hz, silence, and noise fixtures |
| Experimental WAV reader | Tested | Mono PCM16 WAV accepted; malformed RIFF/WAVE, stereo PCM16, and mono PCM8 rejected |
| Experimental pitch trajectory JSON | Tested | Stable tone, ascending glide, and vibrato trajectories retain frame timestamps, raw Hz, and continuous cents; silence/noise remain unvoiced |
| Experimental note hypotheses | Tested | Two-note separated phrase yields two hypotheses; glide/vibrato remain one expressive hypothesis; silence yields none |
| Experimental MIDI projection | Tested | Two-note synthetic phrase exported to MIDI 1.0 Type 0; independent parser verifies keys, timing, note pairs, and projection-loss report on Windows/Ubuntu |
| Real human humming | Not tested | No consented/annotated human corpus available |
| pYIN / CREPE comparison | Tested on synthetic fixtures | pYIN 1.0.1 and CREPE ONNX tiny passed research workflow run 10; detailed results are recorded in the comparator reports; human corpus and quarter-tone validation remain pending |
| UMEM v0.2 draft schema/reference validator | Tested on Windows and Ubuntu | PR #5 CI run 223: 86/86 Python tests passed per platform, including Draft 2020-12 schema validation; research tooling only, not a production C++ validator and not a frozen contract |
| C++ UMEM extension graph validation (PR #7) | Built + tested | PR #7 CI run 213: CMake build and CTest 3/3 passed on Windows and Ubuntu; Python 74/74 passed per platform; PR remains separate and unmerged |
| UMEM production contract | Proposed | v0.2 semantics draft; not frozen or implemented |
| Note segmentation / MIDI export | Not implemented | No production event inference or MIDI writer |
| Live performance / latency | Not implemented or measured | No live capture path |
| FL Studio integration | Not tested | No plugin/DAW adapter exists |

**Latest successful full synthetic + UMEM CI evidence for PR #5:** run 223, commit b525da0705bf78bee833fc5a972fdde6961208e5. Windows and Ubuntu both passed CMake build, CTest 3/3, Python unittest 86/86, full Draft 2020-12 schema tests, synthetic WAV-to-pitch, pitch evaluation, and MIDI projection: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46217569937

**Latest pYIN/CREPE synthetic research:** workflow run 10, same PR #5 head, both jobs passed; pYIN 1.0.1 and CREPE ONNX tiny reports and resolved environments are retained as artifacts: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46217569903

**PR #7 C++ extension hardening:** separate head 1fe7765f77459b1b5153c6350edeb9c9c448a57e passed Windows/Ubuntu build and CTest 3/3, plus Python 74/74 per platform in run 213: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46217044296

**UMEM semantic review (implemented; tested on synthetic/schema cases in PR #5 CI run 223):** The draft now requires at least one track, validates provenance input references against source/provenance records, rejects self-reference and dependency cycles, and requires complete confidence metadata; values declared on a 0..1 scale are range-checked, and calibrated probabilities must use that scale in both semantic and JSON Schema validation. New positive/negative tests are present. The full Python suite contains 86 test methods across seven modules; all 86 passed on Windows and Ubuntu in PR #5 CI run 223.

**UMEM validator hardening (implemented on PR #5; tested in CI run 223):** Malformed provenance input_refs are now excluded from graph construction after structural diagnostics, provenance cycle detection uses iterative traversal to avoid recursion limits, and source/provenance ID collisions are rejected because input_refs is an untyped namespace; malformed entries inside input_refs arrays are diagnosed, and invalid/empty provenance IDs are excluded from graph traversal. The JSON Schema int64 bounds now use exact decimal endpoints (-9223372036854775808 through 9223372036854775807) for timestamps, sample indices, and source duration. Regression tests cover malformed references, a 1,100-node chain, ambiguous IDs, both timestamp overflow directions, valid timestamp endpoints, and sample/source-duration overflow. The full repository unittest suite passed 86/86 on both Windows and Ubuntu in PR #5 CI run 223, including malformed graph input, 1,100-node chain, cross-namespace collision, exact int64 endpoints, overflow/underflow, and full JSON Schema tests.

**YIN configuration hardening (implemented; compiled and tested in PR #5 CI run 223):** The experimental estimator now rejects non-finite configuration values and guards calculated lag bounds before integer conversion; regression cases were added for NaN/infinite sample rates and an extreme finite minimum frequency. CMake build succeeded and CTest passed 3/3 on Windows and Ubuntu in PR #5 CI run 223.

**Static review correction (not execution evidence):** `tests/test_pitch_evaluator.py` was missing `import math` for an extreme-frequency assertion; fixed on `main` in commit `2b4c459ecccc1cfd9b70a0413655872dfcf5f39a`. The full synthetic test suite passed in CI run 223 for the PR #5 head commit; no real-human performance claim follows from synthetic CI.

**Latest CI dispatch incident:** Runs 169–175 created Windows and Ubuntu jobs but failed before runner assignment (`runner_id=0`, `steps=[]`). Run 172 was triggered by a direct push to `main`, confirming the issue is not limited to pull-request events. Runs 173–175 repeated the same failure; the temporary push trigger has since been removed to avoid repeated noise. See [CI runner dispatch incident record](CI_RUNNER_DISPATCH_INCIDENT_2026-11-28.md). The historical runner-dispatch incident is resolved for the current review branches: PR #5 run 223 and PR #7 run 213 both completed successfully. Earlier runs 169–181 remain historical failures and are retained in the incident record; they do not describe current verification status.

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
