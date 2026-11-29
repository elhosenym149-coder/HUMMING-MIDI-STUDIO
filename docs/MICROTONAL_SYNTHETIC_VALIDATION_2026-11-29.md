# HMS — Microtonal Synthetic Pitch Validation

**Status:** Implemented and tested on the experimental YIN pipeline; pYIN/CREPE are research-only comparators. This is synthetic evidence only.

## Fixtures

- `microtone_440_plus_50c`: a stable sine at A4 + 50 cents, generated from the continuous frequency formula (440 × 2^{50/1200}).
- `microtonal_glide_220_plus_100c`: a continuous glide from 220 Hz rising by 100 cents over one second. Phase is analytically integrated from the instantaneous frequency, so the waveform and frame-aligned ground truth describe the same trajectory.

Both fixtures are deterministic, mono PCM16 WAV at 44.1 kHz. The annotation adapter preserves the exact frame-start timestamp and window-center pitch reference.

## Experimental HMS YIN acceptance checks

- Static A4 + 50 cents: median pitch error must be within 2 cents.
- A3 + 150 cents: median pitch error must be within 2 cents.
- The 100-cent glide must remain a continuous trajectory; its start/end pitch-cent difference is checked against a 70–130 cent range.
- Frame-level synthetic evaluation thresholds: 1 cent for the stable microtone and 8 cents for the microtonal glide, with no voicing errors.
- The same fixtures are included in the pYIN 1.0.1 and CREPE ONNX tiny research comparators.

## Cross-platform verification

GitHub Actions toolchain run 230 passed on Windows and Ubuntu for head `576b5573f932c7da5e2be5ce6b2eb69bd52160ab`:
https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46219909553

Both platforms passed CMake configure/build, CTest, Python unittest, deterministic fixture generation, WAV-to-pitch probe, frame-level synthetic evaluation, and MIDI projection. The initial attempt exposed a stale fixture-count assertion (8 expected versus 10 generated); the assertion was corrected to require the two microtonal fixture IDs, and the final run passed.

## Research comparator results

Research workflow run 17 passed both jobs on the same head:
https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46219909544

| Fixture | pYIN 1.0.1 median error | CREPE tiny median error | pYIN voiced | CREPE voiced |
|---|---:|---:|---:|---:|
| A4 + 50 cents | 3.68 cents | 3.04 cents | 83/83 | 101/101 |
| 220 Hz + 100-cent glide | 4.47 cents | 5.80 cents | 83/83 | 100/101 |

- pYIN artifact: `hms-pyin-1.0.1-research`, ID `15293755145`, archive SHA-256 `cff686342a4c9fe1c069378120afd25b8296736599699141d89ad263a3e35f66`; extracted report SHA-256 `aab53e92095568707a939dfaf752f6c022bd4c6ae5a9475f8d9ef51dc483276b`.
- CREPE artifact: `hms-crepe-onnx-tiny-research`, ID `15293406635`, archive SHA-256 `54e5fbdcf589d5448d234b18a8cc866072b919bdef822d2ddf4497fd3d54b7fd`; extracted report SHA-256 `39c3f9c7fef688530dd7ade7a1205c616d8b1c45e951dba72b21b61a51af5f15`.

The estimators use different frame grids and sample rates; these figures are not a strict head-to-head benchmark. CREPE tiny missed one frame on the glide after the explicit 0.5 voicing gate. No estimator is selected from this result.

## Limits and next gate

- No real human humming was used.
- No Arabic maqam corpus, breathy/weak-fundamental voice, octave transition, or noisy human recording was evaluated.
- The synthetic glide is a controlled signal, not a claim about human performance.
- pYIN and CREPE remain optional research comparators, not HMS runtime dependencies.
- Repeat on consented, annotated human recordings and add neutral-third/quarter-tone phrases, bends, and octave transitions before choosing a production estimator.
