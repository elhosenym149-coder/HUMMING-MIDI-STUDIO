# HMS — Exploratory pYIN Comparison

**Status:** Exploratory offline research note; pYIN 0.11.0 and 1.0.1 have been run on deterministic synthetic fixtures. Not a release benchmark and not a dependency adoption.

## Environment and provenance
- Local research runtime: Python 3.13.5, NumPy 2.3.5, librosa 0.11.0.
- librosa 0.11.0 release: https://github.com/librosa/librosa/releases/tag/0.11.0
- Tag-specific license inspected: ISC — https://github.com/librosa/librosa/blob/0.11.0/LICENSE.md
- librosa 1.0.1 (released 2026-11-12) was subsequently installed and tested in isolated GitHub Actions research run 46217205233: https://github.com/librosa/librosa/releases/tag/1.0.1
- No librosa code or package was added to HMS or the production dependency graph.

## Reproducible comparator script
The optional script `tools/compare_pyin.py` runs pYIN over the generated fixture directory and emits a JSON report including raw/gated voiced counts, median F0, ranges, and stable-tone cents error. It is not part of normal CI because librosa is an evaluation-only optional dependency.

Example after generating fixtures and installing the exact librosa version under evaluation:
```bash
python tools/generate_synthetic_fixtures.py --output-dir build/fixtures
python tools/compare_pyin.py --fixture-dir build/fixtures --output build/pyin-report.json
```

## pYIN configuration
- Sample rate: 44,100 Hz.
- Frame length: 2,048 samples.
- Hop length: 512 samples.
- Frequency range: 80–800 Hz.
- Resolution: 0.05 semitones.
- `center=False`, `fill_na=NaN`.
- 83 aligned frames per one-second fixture.

## Observed pYIN results

| Fixture | pYIN voiced frames | Median F0 | Observation |
|---|---:|---:|---|
| 220 Hz sine | 83/83 | 220.468 Hz | Median error 3.68 cents |
| 440 Hz sine | 83/83 | 440.937 Hz | Median error 3.68 cents |
| Harmonic-rich 220 Hz | 83/83 | 220.468 Hz | Median error 3.68 cents |
| 220→330 Hz glide | 83/83 | 275.376 Hz | Tracked range 223.03–327.48 Hz |
| 220 Hz vibrato | 83/83 | 220.468 Hz | Tracked range 216.06–225.62 Hz |
| Silence | 0/83 | — | Correctly unvoiced |
| Seeded low-level noise | 47/83 raw F0 values | 84.513 Hz raw median | Raw F0 output alone contains false voiced candidates |

### Voicing-probability observation
For the seeded-noise fixture, pYIN's returned voiced-probability values were 0.01 across frames. Applying a research-only gate of `voiced_prob >= 0.5` reduced the noise fixture to 0/83 voiced frames while preserving 83/83 voiced frames for the stable-tone, harmonic, glide, and vibrato fixtures.

This demonstrates that pYIN's F0 output must be interpreted together with its voicing probability; non-NaN F0 alone is not sufficient.

## Comparison with the HMS C++ YIN experiment
The C++ YIN CLI produced these CI results on the same deterministic WAV fixture definitions (full run 106):
- 220 Hz: median 220.001055 Hz, absolute error 0.008302 cents, 83/83 voiced frames.
- 440 Hz: median 440.018874 Hz, absolute error 0.074262 cents, 83/83 voiced frames.
- Harmonic-rich 220 Hz: median 220.001065 Hz, absolute error 0.008384 cents, 83/83 voiced frames.
- Silence: 0/83 voiced frames.
- Seeded low-level noise: 0/83 voiced frames.

These synthetic results are not evidence that the current YIN baseline is generally more accurate than pYIN. The estimators use different internal algorithms, voicing policies, and confidence semantics. A meaningful selection requires a broader annotated corpus, identical preprocessing, explicit voicing thresholds, and error reporting by fixture stratum.

## Decision
- Keep the independent C++ YIN implementation as an experimental baseline only.
- Keep librosa pYIN as an offline research comparator only.
- Do not ship or link librosa in the native runtime.
- Repeat this comparison using the current upstream librosa 1.0.1 and consented human humming fixtures before any estimator selection.
- CREPE comparison remains pending.



## Revalidation with librosa 1.0.1 — final PR #5 head

The exact PR #5 head `3dac845d373adabb60ea7d273a1300dba370f0cf` was tested by research workflow run 13:
https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46217840199

The pYIN job completed successfully with the exact version gate `librosa==1.0.1`. Its report and resolved environment are in artifact `hms-pyin-1.0.1-research` (artifact ID `15292571525`; archive SHA-256 `00ca23166b3b98bca7b9884aa0286007096f002227220f9c7db918d7ba90dffa`). The extracted report SHA-256 is `1760113dfc83aaf47758fd38059e27ce63f4e79fc58b9c39c1b96356a5c2a526`; the environment file SHA-256 is `93f436c5297869e4ab2b695adc83c3765236fd357af344cf1d634cd3e4a49156`. The artifact is retained by GitHub Actions until 2026-12-13.

**Environment:** Python 3.12.16, librosa 1.0.1, NumPy 2.5.5, SciPy 1.18.1, Numba 0.68.1, llvmlite 0.50.0. The artifact includes the complete resolved `pip freeze`; it is a one-off research environment, not a production lockfile.

| Fixture | Median absolute pitch error | Mean absolute pitch error | Voicing result |
|---|---:|---:|---|
| 220 Hz sine | 3.68 cents | 5.07 cents | 83/83 voiced |
| 440 Hz sine | 3.68 cents | 3.63 cents | 83/83 voiced |
| Harmonic-rich 220 Hz | 3.68 cents | 3.68 cents | 83/83 voiced |
| 220→330 Hz glide | 3.82 cents | 3.75 cents | 83/83 voiced |
| 220 Hz vibrato | 4.98 cents | 5.03 cents | 83/83 voiced |
| Silence | — | — | 0 false positives; 83 true negatives |
| Seeded low-level noise | — | — | 38 raw finite F0 candidates; probability gate 0.5 reduced this to 0/83 voiced |

The noise fixture's voiced probability was 0.01 across frames. The first fixture took about 8.64 seconds, consistent with one-time JIT warm-up; later fixtures took roughly 0.13–0.17 seconds each. These are single-run timings, not a benchmark. The `0.5` voiced-probability threshold is an explicit experiment parameter and is not claimed to be calibrated.

**Interpretation:** pYIN 1.0.1 tracked the synthetic stable tones, glide, and vibrato with low cents error and rejected seeded noise after applying its voiced-probability output. Raw finite F0 alone still produced 38 candidate frames on noise. This supports keeping pYIN as a useful offline comparator, not choosing it as the final HMS estimator. Human humming, Arabic quarter-tone behavior, breathy voices, octave transitions, and cross-device generalization remain untested.
