# HMS — Experimental YIN Baseline

**Status:** Isolated experimental implementation; compiled and passed controlled synthetic tests on Windows and Ubuntu CI; not selected as production estimator.

## Implementation
- Independent C++17 implementation under `experiments/yin_baseline/`.
- Configurable sample rate, pitch range, threshold, minimum RMS, and maximum accepted normalized difference.
- Fixed comparison-window length across lags.
- Cumulative mean normalized difference (CMND), first-threshold local minimum, fallback global minimum, and parabolic lag interpolation.
- Returns voicing, frequency in Hz, a method-specific confidence score, RMS, and period in samples.

## Synthetic tests
- Successful cross-platform run (includes the YIN target and test): https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46177148816
- Stable 220 Hz and 440 Hz sine waves.
- Harmonic-rich 220 Hz signal with second and third harmonics.
- Silence must remain unvoiced.
- Deterministic low-level noise must remain unvoiced.

The current tests are plumbing and controlled-signal checks only. They do not establish accuracy on real humming, glides, vibrato, breathy voices, noisy rooms, or maqam passages. The confidence score is not a calibrated probability.

## Known limitations / next experiments
- No WAV decoder or frame scheduler is connected yet.
- No temporal continuity, octave correction, onset/offset inference, or note segmentation.
- Fixed-window YIN can struggle with rapid pitch movement and weak fundamentals.
- Compare against pYIN and CREPE on identical synthetic and consented humming fixtures.
- Add octave-error, voiced/unvoiced, cents-error, and runtime reports before considering production adoption.

## Production boundary
This experiment is deliberately outside the production module tree and is not wired into a user-facing executable or MIDI exporter. Promotion requires benchmark evidence, design review, and an explicit ADR.
