# HMS — Machine Learning Model Inventory & Integration Plan

**Review date:** 2026-11-29  
**Baseline:** main plus PR #14 live-VST3 branch.  
**Status:** Inventory and integration decisions. This document does not claim that the candidate models are already integrated into the production runtime.

## 1. Existing model-related assets found in HMS

| Asset | What is actually in the repository | Runtime status |
|---|---|---|
| Independent C++ YIN-family estimator | Source, WAV reader, synthetic fixtures and CLI | Experimental baseline; not ML |
| librosa pYIN comparator | Optional Python comparison script and CI research workflow; pYIN 1.0.1 synthetic report | Research-only; not shipped |
| CREPE tiny ONNX comparator | Optional comparison script, pinned `crepe-predictor==0.2.0`, checkpoint hash/provenance notes and prior CI artifact | Research-only; no model weights shipped in repository |
| Live C++ pitch tracker | YIN-like periodicity analysis in the PR #14 VST3 path | Native DSP baseline; not a learned model |
| Maqam interpreter | Fixed interval tables for eight maqamat | Deterministic rules; not learned maqam recognition |
| Basic Pitch / RMVPE / Demucs | Not integrated in current HMS source tree | External candidates only |

**Important correction:** HMS previously had pYIN and CREPE comparison experiments, not a production ML model ensemble. The PR #14 VST3 itself uses the native tracker and does not call CREPE or pYIN.

## 2. External model candidates reviewed

### A. Spotify Basic Pitch — polyphonic note transcription

- Upstream: https://github.com/spotify/basic-pitch
- Purpose: lightweight neural automatic music transcription; multi-pitch note events and pitch bends; designed to work best on one instrument at a time.
- Input/output: audio to note-event/MIDI-oriented predictions; resamples to 22,050 Hz and downmixes to mono.
- Runtime options documented upstream: TensorFlow, CoreML, TensorFlow Lite and ONNX; upstream README describes platform-specific runtime selection.
- Code license: Apache-2.0. The upstream model card also identifies Apache-2.0.
- HMS decision: **adopt as an isolated offline benchmark/integration candidate for polyphonic instrument-track transcription**, not as the humming F0 truth source and not as a mandatory VST3 real-time dependency.
- Required HMS work: pin a release/commit; verify exact model artifact hashes and license notices; wrap inference behind a replaceable adapter; map note and pitch-bend output into UMEM without destructive quantization; benchmark on instrument-separated and mixed recordings; record CPU/RAM and timing.
- Limitation: the upstream training/model domain is general instrument transcription, not Arabic maqam humming. Its semitone-oriented note representation cannot replace HMS continuous-pitch/quarter-tone analysis.

### B. RMVPE — vocal F0 estimator

- Research: Wei et al., INTERSPEECH 2023, “RMVPE: A Robust Model for Vocal Pitch Estimation in Polyphonic Music”.
- Upstream: https://github.com/Dream-High/RMVPE
- Purpose: vocal fundamental-frequency estimation in polyphonic music; useful as an independent vocal pitch candidate alongside YIN/pYIN/CREPE.
- Upstream source repository advertises Apache-2.0. A third-party inference wrapper exists, but wrapper/checkpoint provenance is separate from the original research source.
- HMS decision: **benchmark candidate for offline humming/vocal F0**, not yet approved for bundling.
- Required gate: identify the exact checkpoint source and hash, verify the checkpoint's redistribution terms independently, reproduce inference from the upstream implementation, test breathy/weak voices, slides, vibrato, octave errors and quarter-tone sweeps, and compare on the same annotated human-humming set.
- No RMVPE checkpoint is currently committed or bundled in HMS.

### C. CREPE tiny ONNX — neural pitch estimator

- HMS already has a reproducible synthetic comparator using `crepe-predictor==0.2.0`, ONNX Runtime CPU, tiny checkpoint SHA-256 `345b8ed787dc94236f237f234c6fb3f3f389291315b44909643c011b7a16f8c7`.
- Synthetic screening reported low errors on selected tones/glides, but pYIN sometimes performed better on the same limited set. This is not a human-humming benchmark.
- HMS decision: keep as optional comparator/ensemble candidate. Verify upstream checkpoint rights/provenance before redistribution. Do not add TensorFlow or a Python runtime to the VST3 audio thread.

### D. librosa pYIN — probabilistic offline F0

- HMS has an optional comparator script and synthetic run for librosa 1.0.1.
- License: ISC for librosa.
- HMS decision: retain as an offline reference estimator/evaluation oracle only; not a production native dependency.
- Voicing probability must be preserved and interpreted. Finite F0 output alone is not a voiced decision.

### E. Demucs — source separation

- Upstream: https://github.com/facebookresearch/demucs
- Code repository is MIT and was archived in 2025.
- HMS decision: **do not bundle its pretrained weights by default**. The model's training-data/weight distribution rights are not established merely by the source-code MIT license; investigate a model with explicitly cleared weight provenance if stem separation becomes a required feature.
- If a user supplies separated stems, HMS may process those stems without bundling Demucs.

## 3. Model routing architecture

All models must implement adapters that emit the same time-aligned, confidence-bearing observations. Model outputs are proposals, not canonical truth.

```text
Audio / Mic / DAW input
        |
  Audio normalization + source timeline
        |
  Model Router (offline or bounded live mode)
        |
  +-----+---------+----------+-----------+
  |               |          |           |
YIN baseline   CREPE ONNX  RMVPE      pYIN
  |               |          |           |
  +--------- F0 / voicing consensus -----+
                    |
            Pitch trajectory
                    |
       Note / onset / offset inference
                    |
         Maqam & microtonal analysis
                    |
              UMEM events
                    |
       +------------+-------------+
       |            |             |
   MIDI editor   MIDI export   Arrangement
                                  |
                     Basic Pitch candidate
                     for polyphonic stems
```

### Mandatory adapter contract

Every model adapter must declare:
- stable model ID, exact version/commit, model artifact SHA-256 and license/provenance record;
- accepted sample rate, channel policy, frame hop/window, input normalization;
- timestamp anchor convention (frame start/center), latency and chunking behavior;
- output F0 in Hz (continuous), voiced/unvoiced state, raw confidence/probability and model diagnostics;
- explicit unavailable/error states; never replace unvoiced with guessed notes;
- deterministic configuration and resource limits.

The router must retain each model's raw output and provenance. Consensus may reject outliers or lower confidence, but must not silently average away vibrato, slides, ornaments, or quarter-tones. The live audio callback must never download, initialize, or run a Python model. Learned models execute in bounded worker/offline contexts; the live path uses only validated, preloaded, real-time-safe inference.

## 4. Model roles in the complete HMS product

| HMS workflow | Primary approach | ML contribution |
|---|---|---|
| Human humming, offline | RMVPE + CREPE + pYIN comparison/consensus, with native fallback | Robust F0 and voicing hypotheses |
| Human humming, live | Bounded native inference path, selected only after target-device benchmarks | Optional preloaded compact model only if real-time-safe |
| Instrument audio to MIDI | Basic Pitch candidate plus native pitch/event diagnostics | Polyphonic note/contour hypotheses |
| Drawn melody | Deterministic geometry-to-time/pitch engine | Optional learned gesture-to-performance model only after data exists |
| Maqam/tonic/modulation | Music-theory constraints + musician-reviewed data | A future supervised classifier/ranker; no existing candidate is assumed to understand Arabic maqamat reliably |
| Arrangement generation | Explicit editable rule/pattern knowledge first | Future trained ranking/generation models with provenance and human-editable output |
| Audio stem preparation | External user-provided stems initially | Optional replaceable separator only after weight/data license clearance |

## 5. Training and data policy

- Do not claim to train a maqam model without a curated, musician-reviewed, rights-cleared dataset.
- Build an opt-in, consented humming corpus with annotations for tonic, maqam, continuous pitch, note boundaries, vibrato, slides, ornaments, voice type/range and recording conditions.
- Keep train/validation/test splits speaker-disjoint to prevent identity leakage.
- Record dataset license, consent, source hashes, annotation version, model commit, hyperparameters and checkpoint hash for every trained model.
- No private user recording is uploaded to third-party services by default. Inference is local unless the user explicitly chooses otherwise.
- Model updates require regression tests against the frozen corpus and prior model versions.

## 6. Integration sequence

1. Add the shared `PitchObservation` / `PitchTrajectory` adapter contract to the core and test timestamp/units/confidence invariants.
2. Convert existing YIN, pYIN and CREPE experiments to emit the same report schema; do not yet ship them as a runtime ensemble.
3. Add RMVPE as an isolated optional research runner; verify exact checkpoint provenance and hash.
4. Add Basic Pitch as an isolated offline transcription runner; map outputs into UMEM and measure pitch-bend loss.
5. Build the same-input annotated humming/instrument corpus and run all candidate models on it.
6. Select offline defaults only from measured accuracy, CPU/RAM, latency, licensing and target-device evidence.
7. Design live inference only after a compact model passes real-time callback isolation, bounded latency, no-allocation and recovery tests.

## 7. Acceptance criteria

- Model registry identifies every bundled and optional model, with no hidden downloads.
- Every shipped model has pinned source/version/hash/license and third-party notices.
- Offline humming and instrument transcription are compared on the same frozen, annotated data.
- Raw pitch curves and uncertainty remain accessible after inference.
- Quarter-tone, glide, vibrato and octave-transition tests are mandatory.
- Maqam recognition claims require separate musician-reviewed evaluation; a chromatic pitch model is not a maqam model.
- The plugin never blocks its audio thread for model inference, network access, disk model downloads or unbounded allocations.
- A model is not “integrated” until its adapter is connected to the product pipeline and has executable tests.

## References reviewed

- Spotify Basic Pitch repository and README: https://github.com/spotify/basic-pitch
- Spotify Basic Pitch model card: https://huggingface.co/spotify/basic-pitch
- RMVPE original research implementation: https://github.com/Dream-High/RMVPE
- RMVPE paper: https://doi.org/10.21437/Interspeech.2023-528
- CREPE original project: https://github.com/marl/crepe
- HMS CREPE and pYIN experiment notes: `docs/CREPE_EXPLORATORY_COMPARISON.md`, `docs/PYIN_EXPLORATORY_COMPARISON.md`
- Demucs repository: https://github.com/facebookresearch/demucs
