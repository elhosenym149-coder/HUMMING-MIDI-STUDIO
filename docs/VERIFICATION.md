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
| Frame-level evaluation harness | Tested on synthetic fixtures | Reports voicing precision/recall/F1, cents error, gross/octave errors, and unmatched frames; PR #7 CI run 210 passed on Windows and Ubuntu |
| Experimental YIN estimator | Built + tested | 220 Hz, 440 Hz, harmonic-rich 220 Hz, silence, and noise fixtures |
| Experimental WAV reader | Tested | Mono PCM16 WAV accepted; malformed RIFF/WAVE, stereo PCM16, and mono PCM8 rejected |
| Experimental pitch trajectory JSON | Tested | Stable tone, ascending glide, and vibrato trajectories retain frame timestamps, raw Hz, and continuous cents; silence/noise remain unvoiced |
| Experimental note hypotheses | Tested | Two-note separated phrase yields two hypotheses; glide/vibrato remain one expressive hypothesis; silence yields none |
| Experimental MIDI projection | Tested | Two-note synthetic phrase exported to MIDI 1.0 Type 0; independent parser verifies keys, timing, note pairs, and projection-loss report on Windows/Ubuntu |
| Real human humming | Not tested | No consented/annotated human corpus available |
| pYIN / CREPE comparison | Exploratory pYIN tested | librosa 0.11.0 synthetic comparison documented; repeat with current 1.0.1 and evaluate CREPE on annotated corpus |
| UMEM v0.2 draft schema/reference validator | Tested on PR #7 branch | Python unittest 74/74 passed on Windows and Ubuntu in CI run 210; research tooling only, not a frozen contract. The separate C++17 in-memory domain validator remains experimental. |
| UMEM production contract | Proposed | v0.2 semantics draft; not frozen or implemented |
| Note segmentation / MIDI export | Not implemented | No production event inference or MIDI writer |
| Live performance / latency | Not implemented or measured | No live capture path |
| FL Studio integration | Not tested | No plugin/DAW adapter exists |

**Latest successful PR #7 full synthetic + experimental C++ UMEM CI evidence:** run 210, head 538552c30423fae94cf363d2f6866e4f95612a1b; Windows and Ubuntu passed native build, CTest 3/3, Python 74/74, WAV-to-pitch, synthetic evaluation, and MIDI projection: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46216815405. PR #5 has a separate 86/86 test pass in run 211.

**Experimental C++ UMEM core (implemented; repository build/test passed in PR #7 CI run 210):** `experiments/umem_core` contains a JSON-library-neutral draft model, semantic validator, and CTest target. It covers source/provenance/track/event IDs, provenance DAG cycles, source spans, confidence, pitch/expression curves, tempo, interpretation, and extension values. It is not a production API and is not connected to a JSON codec. PR #7 adds iterative extension-value graph validation and null/cycle regression cases; only an isolated reproduction of that traversal was compiled locally.

**UMEM semantic review (implemented; tested in PR #7 CI run 210):** The draft now requires at least one track, validates provenance input references against source/provenance records, rejects self-reference and dependency cycles, and requires complete confidence metadata; values declared on a 0..1 scale are range-checked, and calibrated probabilities must use that scale in both semantic and JSON Schema validation. New positive/negative tests are present. The PR #7 branch contains 74 Python tests, all of which passed on Windows and Ubuntu in run 210.

**YIN configuration hardening (implemented; compiled and tested in CI run 210):** The experimental estimator now rejects non-finite configuration values and guards calculated lag bounds before integer conversion; regression cases were added for NaN/infinite sample rates and an extreme finite minimum frequency. CMake build and CTest passed 3/3 on Windows and Ubuntu.

**Static review correction (not execution evidence):** `tests/test_pitch_evaluator.py` was missing `import math` for an extreme-frequency assertion; fixed on `main` in commit `2b4c459ecccc1cfd9b70a0413655872dfcf5f39a`. The synthetic test suite passed on the PR #7 head in CI run 210; this does not establish real-human performance.

**Latest CI dispatch incident:** Runs 169–175 created Windows and Ubuntu jobs but failed before runner assignment (`runner_id=0`, `steps=[]`). Run 172 was triggered by a direct push to `main`, confirming the issue is not limited to pull-request events. Runs 173–175 repeated the same failure; the temporary push trigger has since been removed to avoid repeated noise. See [CI runner dispatch incident record](CI_RUNNER_DISPATCH_INCIDENT_2026-11-28.md). The historical runner-dispatch incident is resolved for the current PR branches: PR #5 passed run 211 and PR #7 passed run 210. The pYIN 1.0.1 / CREPE comparison and consented human corpus remain open research tasks.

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


## CI revalidation snapshot — 2026-11-29

GitHub Actions run 208 (commit `05abaf565838d9d0e28ce0182ddbf27e6ff49b70`, PR #5 branch) completed successfully on Windows and Ubuntu: native CMake build passed, CTest passed 3/3 on each platform, and Python unittest passed 86/86 on each platform. The pinned Draft 2020-12 schema validator, schema/example/round-trip checks, synthetic WAV-to-pitch probe, synthetic pitch evaluation, and MIDI projection steps also passed.

**Important scope:** run 208 does not contain PR #7's separate head commit `f59c204c64e6328022c1ed48c8e8623e4bb34144`; therefore it is not evidence for the iterative C++ extension-cycle changes in PR #7. Dedicated PR #7 CI run 210 completed successfully on Windows and Ubuntu: native CMake build passed, CTest passed 3/3 on each platform, Python unittest passed 74/74 on each platform, and the WAV-to-pitch, synthetic evaluation, and MIDI projection steps passed. This validates the exact PR #7 head commit recorded above. The isolated C++17 traversal harness and million-case arithmetic oracle remain supplemental evidence, not the primary repository test result.
