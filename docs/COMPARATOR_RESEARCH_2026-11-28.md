# HMS — Pitch Comparator Research Snapshot

**Review date:** 2026-11-28  
**Status:** Desk research only. No comparator package or model is adopted by HMS.

## 1. librosa / pYIN 1.0.1

- Official PyPI release record lists librosa 1.0.1, released 2026-11-12, with ISC license and Python >=3.12.
- Versioned API documentation describes pYIN as YIN candidate estimation followed by Viterbi decoding for the most likely F0 sequence and voicing flags.
- The documented 1.0.1 default resolution is 0.1 semitone. HMS's optional tools/compare_pyin.py explicitly sets 0.05 semitone by default. This is intentional but must be reported as a configured experiment parameter, not mistaken for the library default.
- center=False means each frame begins at y[t * hop_length], matching the current HMS experimental YIN trajectory's frame-start timestamp convention when frame length and hop length are identical.
- The comparator gates finite F0 values by voiced_probability >= threshold; a finite F0 alone does not establish that a frame is voiced.

### Evidence boundary
- The earlier exploratory run used librosa 0.11.0, not 1.0.1.
- The current environment inspected for this snapshot still has librosa 0.11.0; 1.0.1 was not installed or executed here.
- The 1.0.1 changelog lists memory optimizations in YIN/pYIN, among other changes. This does not establish a measurable accuracy or speed change for HMS fixtures.
- No result in this document is a benchmark result for version 1.0.1.

### Next reproducible run
Run `python tools/compare_pyin.py --fixture-dir build/fixtures --require-librosa-version 1.0.1 --output build/pyin-1.0.1-report.json` in an isolated Python >=3.12 environment. The script now applies the shared HMS frame-level evaluator to each pYIN trajectory, checks frame count/alignment, records exact librosa/NumPy/Python versions, fixture and manifest SHA-256 values, per-fixture runtime, and the explicit window-start/window-center convention. Defaults are frame length 2048, hop 512, fmin 80 Hz, fmax 800 Hz, resolution 0.05 semitone, center=False, and voiced-probability threshold 0.5. Do not change these settings silently between versions.

## 2. CREPE

- The original CREPE repository describes a monophonic pitch tracker based on a convolutional neural network operating directly on time-domain waveform input.
- Its README advertises an MIT license for the package and documents TensorFlow as its runtime dependency.
- The original repository's setup script downloads pretrained weight artifacts as part of package setup.

### Adoption and evidence boundary
- Repository/package licensing alone is not sufficient to establish the licensing and provenance of separately distributed pretrained weights.
- Exact weight artifact provenance, redistribution terms, checksums, runtime compatibility, and a reproducible inference environment have not yet been verified.
- CREPE is not installed or executed in the current HMS environment. No accuracy or performance claim is made.
- Do not introduce TensorFlow or CREPE into the production dependency graph based on this desk review.

### Next research gate
Inspect the exact upstream release/tag, source license, model-weight download source and terms, dependency tree, and supported Python/TensorFlow versions. Only then create an isolated comparator environment and run the same fixture manifest. Record raw outputs, confidence/voicing policy, frame alignment, runtime, memory, and all exclusions.

## 3. Decision

Keep both pYIN and CREPE as optional offline comparators only. The independently authored C++ YIN implementation remains an experimental baseline, not a selected production estimator. Selection requires identical-input comparisons and, ultimately, a consented human-humming corpus with reviewed annotations.
