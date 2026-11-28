# HMS — Verification & QA Policy

**Current state:** documentation foundation only. No production implementation or test suite is claimed.

## Status vocabulary
- **Proposed:** described, not sufficiently researched.
- **Researched:** options/evidence reviewed; no implementation implied.
- **Implemented:** code exists in this repository.
- **Built:** reproducible build completed in a recorded environment.
- **Tested:** defined procedure ran and results were recorded.
- **Verified:** acceptance criteria passed with sufficient evidence for the stated scope.

Never infer one status from another.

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

## Current verification statement
At initialization this repository contains project documentation only. No production source implementation, successful build, automated test result, latency measurement, or FL Studio verification is asserted.
