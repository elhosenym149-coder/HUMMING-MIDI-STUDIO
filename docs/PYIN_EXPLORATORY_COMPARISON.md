# HMS — Exploratory pYIN Comparison

**Status:** Exploratory offline research note; not a release benchmark and not a dependency adoption.

## Environment and provenance
- Local research runtime: Python 3.13.5, NumPy 2.3.5, librosa 0.11.0.
- librosa 0.11.0 release: https://github.com/librosa/librosa/releases/tag/0.11.0
- Tag-specific license inspected: ISC — https://github.com/librosa/librosa/blob/0.11.0/LICENSE.md
- The current upstream release at review time is librosa 1.0.1 (2026-11-12); it was not installed or tested in this run: https://github.com/librosa/librosa/releases/tag/1.0.1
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
