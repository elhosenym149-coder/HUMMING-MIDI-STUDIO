# HMS Offline Pitch Model Adapter Contract

**Status:** implemented reference contract and consensus utility; backend inference adapters remain separate integrations.

## Purpose
Normalize independent offline estimators (native YIN, pYIN, CREPE, RMVPE and future models) into one timestamped observation format. Preserve each model's output and uncertainty rather than treating a model's guess as ground truth.

## Input
`hms.pitch_observations.v1` JSON envelope:
- `estimators[]`: unique `model_id`, optional positive `weight`, ordered `frames[]`.
- Each frame: integer non-negative `time_ns`, boolean `voiced`, positive finite `f0_hz` when voiced (otherwise null), and finite `confidence` in [0,1].
- Confidence is a model support score unless calibration has been independently demonstrated. Do not call it a probability by default.
- Timestamps are strictly increasing within each estimator. Estimator weights are explicit and are not learned from the same clip.

## Fusion
`tools/hms_pitch_consensus.py` aligns nearest observations to the first estimator's timeline within a configurable tolerance and computes a confidence/weight weighted median in cents relative to A4. It reports pitch spread, model count, and all matched raw observations. It does not smooth, quantize, remove vibrato, infer maqam, or alter the source observations.

## Output
`hms.pitch_consensus.v1` contains the fused continuous F0 trajectory and raw matched observations. Unmatched frames outside the tolerance are not silently interpolated. The first estimator defines the reference timeline.

## Runtime boundary
- Offline worker only. No Python, model loading, disk I/O, allocation-heavy inference, or network activity in the VST3 audio callback.
- No implicit model downloads. Model weights require separate source, hash, license, and redistribution review.
- A missing backend is an explicit unavailable state; never substitute fabricated predictions.
- Live VST3 continues to use its bounded native DSP path until a preloaded inference backend passes worst-case latency, CPU, memory, and host stability tests.

## Current integration truth
This contract and deterministic fusion utility are executable and unit-tested. It does **not** claim RMVPE or CREPE inference has been wired into the product runtime; adapters must export this contract before fusion can consume their outputs. Basic Pitch remains a separate polyphonic instrument transcription path, not an F0 estimator.
