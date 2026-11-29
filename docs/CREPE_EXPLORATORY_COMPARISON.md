# HMS — Exploratory CREPE ONNX Comparison

**Status:** Research-only synthetic comparison; no HMS runtime dependency or model adoption.

## Implementation under test

- Package: `crepe-predictor==0.2.0`, pinned for this experiment.
- Inference: ONNX Runtime on CPU; no TensorFlow or PyTorch in the inference environment.
- Model capacity: `tiny` only.
- Checkpoint size: 2,000,550 bytes.
- Checkpoint SHA-256: `345b8ed787dc94236f237f234c6fb3f3f389291315b44909643c011b7a16f8c7`.
- Checkpoint source: https://media.githubusercontent.com/media/mxmpl/crepe-predictor/main/checkpoints/tiny.onnx
- The package verifies the downloaded checkpoint against its embedded SHA-256 before loading it. The model binary was not committed to HMS or included in the research artifact.
- Package source/license: https://github.com/mxmpl/crepe-predictor ; MIT license. The original CREPE model is described at https://github.com/marl/crepe.

## Reproducibility

GitHub Actions research workflow run 12 (combined pYIN + CREPE research run), exact HMS head `9625e4277181559849adf47a855b0c5e063aea44`:
https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46217729447

Environment:
- Python 3.12.16
- crepe-predictor 0.2.0
- librosa 1.0.1
- NumPy 2.5.5
- ONNX Runtime 1.32.0
- SciPy 1.18.1

The complete resolved environment and JSON report are stored in the GitHub Actions artifact `hms-crepe-onnx-tiny-research` (artifact SHA-256 `150fb2b15439e275f98698d7dd4f29ca24a9fc705dcec1865a503f5133afeb2f`). The report records the fixture manifest hash, each fixture hash, exact checkpoint hash, parameters, frame counts, voicing metrics, cents errors, and single-run timings.

Configuration:
- Audio resampled to 16 kHz mono.
- Centered frames, 10 ms frame shift.
- Viterbi smoothing disabled to expose frame-local model output.
- Research-only voicing gate: probability >= 0.5.
- Model capacity: tiny.
- Same deterministic source fixtures as the pYIN comparison.

## Results

| Fixture | Median absolute pitch error | Mean absolute pitch error | Gated voiced frames | Voicing F1 |
|---|---:|---:|---:|---:|
| 220 Hz sine | 6.93 cents | 6.75 cents | 100/101 | 0.995 |
| 440 Hz sine | 1.56 cents | 1.35 cents | 101/101 | 1.000 |
| Harmonic-rich 220 Hz | 4.02 cents | 3.95 cents | 101/101 | 1.000 |
| 220→330 Hz glide | 3.05 cents | 4.08 cents | 101/101 | 1.000 |
| 220 Hz vibrato | 7.17 cents | 7.00 cents | 99/101 | 0.990 |
| Silence | — | — | 0/101 | 0 false positives |
| Seeded low-level noise | — | — | 0/101 | 0 false positives |

No gross pitch errors above 50 cents and no octave errors were recorded on voiced frames. The 220 Hz sine had one unvoiced frame at the first centered window; vibrato had two. Silence and seeded noise were fully rejected by the explicit 0.5 probability gate.

Observed per-one-second-fixture CPU processing time was approximately 0.084–0.092 seconds on the GitHub Ubuntu runner. This is a single-run observation, not a stable performance benchmark.

## Comparison with pYIN 1.0.1

| Fixture | pYIN 1.0.1 median error | CREPE tiny median error |
|---|---:|---:|
| 220 Hz sine | 3.68 cents | 6.93 cents |
| 440 Hz sine | 3.68 cents | 1.56 cents |
| Harmonic-rich 220 Hz | 3.68 cents | 4.02 cents |
| 220→330 Hz glide | 3.82 cents | 3.05 cents |
| 220 Hz vibrato | 4.98 cents | 7.17 cents |

Both comparators rejected silence and seeded noise after the explicit 0.5 voicing-probability gate. pYIN had no missed voiced frames on these fixtures; CREPE tiny missed one frame on the 220 Hz tone and two on vibrato.

**This is not a strict head-to-head benchmark.** pYIN uses 44.1 kHz, a 2,048-sample window, 512-sample hop, and non-centered frames; CREPE uses 16 kHz, a 1,024-sample model window, 10 ms hop, and centered frames. Their timestamp grids, windows, and estimator semantics differ. The comparison is a useful screening experiment only.

## Engineering interpretation

- CREPE tiny is promising on the 440 Hz tone and glide, but its 220 Hz and vibrato median errors are higher than pYIN 1.0.1 in this specific synthetic set.
- The tiny checkpoint is small enough for a CPU-only research comparator, but this does not establish real-time performance on target HMS devices.
- CREPE uses 360 pitch bins over roughly 7,180 cents; local weighted averaging produces sub-bin estimates, but quarter-tone and fine expressive accuracy must be tested directly.
- The 0.5 voicing threshold is an experiment setting, not a calibrated probability threshold.
- The original CREPE project lists multiple training datasets (including MIR-1K, Bach10, RWC-Synth, MedleyDB, MDB-STEM-Synth, and NSynth). Dataset and model-weight provenance must be reviewed independently before any redistribution or product use.
- The package and checkpoint remain evaluation-only. Do not add the package, ONNX Runtime, or model weights to HMS production dependencies on the basis of synthetic tests.

## Next validation gate

1. Add exact quarter-tone / microtonal sweeps, bends, vibrato rates, octave transitions, breathy and weak-fundamental cases.
2. Run YIN, pYIN, and CREPE on the same annotated human-humming clips, with the same sample rate, frame grid, and evaluation conventions.
3. Measure CPU/RAM and sustained latency on the actual target devices.
4. Review model-weight and training-data provenance before considering distribution.
5. Select an estimator only after real-human and Arabic maqam-specific evidence; do not choose from the current synthetic table.
