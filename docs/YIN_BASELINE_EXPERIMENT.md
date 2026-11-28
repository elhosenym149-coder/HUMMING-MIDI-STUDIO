# HMS — Experimental YIN Baseline

**Status:** Isolated experimental implementation; end-to-end synthetic WAV-to-pitch checks passed on Windows and Ubuntu CI. Not selected as the production estimator.

## Implementation
- Independent C++17 YIN-family implementation under `experiments/yin_baseline/`.
- Configurable sample rate, pitch range, threshold, minimum RMS, and maximum accepted normalized difference.
- Fixed comparison-window length across lags.
- Cumulative mean normalized difference (CMND), first-threshold local minimum, fallback global minimum, and parabolic lag interpolation.
- Returns voiced/unvoiced, frequency in Hz, method-specific confidence score, RMS, and period in samples.
- Strict experimental WAV reader: mono PCM16 only; unsupported channel layouts and encodings are rejected.
- Offline diagnostic CLI: 2048-sample frames, 512-sample hop, median F0, voiced ratio, and optional pitch-error check.
- Optional trajectory JSON preserves frame sample index, integer nanosecond timestamp, voiced state, raw Hz, continuous cents relative to A4, method-specific confidence, and RMS.

## Synthetic test coverage
- Stable 220 Hz and 440 Hz sine waves.
- Harmonic-rich 220 Hz signal with second and third harmonics.
- Silence and deterministic low-level noise must remain unvoiced, both in unit tests and through the WAV CLI.
- Ascending 220-to-330 Hz glide and vibrato trajectory checks.
- Trajectory values must preserve Hz and continuous cents; timestamps must be strictly increasing.
- Malformed RIFF/WAVE, stereo PCM16, and mono PCM8 inputs are rejected.

## Recorded C++ CLI results
| Fixture | Median F0 | Error | Voiced frames |
|---|---:|---:|---:|
| 220 Hz sine | 220.001055 Hz | 0.008302 cents | 83/83 |
| 440 Hz sine | 440.018874 Hz | 0.074262 cents | 83/83 |
| Harmonic-rich 220 Hz | 220.001065 Hz | 0.008384 cents | 83/83 |
| Silence | — | — | 0/83 |
| Seeded noise | — | — | 0/83 |

These figures describe only the specified synthetic fixtures and the current experimental configuration.
- The Python fixture generator is tested for deterministic bytes and SHA-256 manifest output.

**Successful full CI run (Windows + Ubuntu):** https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46177709000

## What the result means
This demonstrates that the experimental pipeline can read the controlled PCM16 fixtures, estimate their pitch, and retain synthetic continuous-pitch movement in a diagnostic trajectory. It does not demonstrate human humming transcription quality.

The confidence score is a method-specific periodicity indicator, not a calibrated probability.

## Known limitations
- No production decoder or approved general audio format support.
- No temporal continuity correction, octave correction, onset/offset inference, note segmentation, UMEM integration, or MIDI output.
- Fixed-window YIN can struggle with rapid pitch movement and weak fundamentals.
- Synthetic fixtures do not represent human vocal anatomy, breathiness, consonants, room acoustics, or microphone response.

## Next experiments
- Compare against pYIN and CREPE on identical fixtures.
- Acquire consented human humming samples and reviewed annotations.
- Add octave-error, voiced/unvoiced, cents-error, and runtime reports.
- Test sample-rate and pitch-range boundaries.
- Review whether the estimator should be promoted, replaced, or combined with another method.

## Production boundary
This experiment is outside the production module tree and is not wired into a user-facing executable or MIDI exporter. Promotion requires benchmark evidence, UMEM contract approval, design review, and an explicit ADR.
