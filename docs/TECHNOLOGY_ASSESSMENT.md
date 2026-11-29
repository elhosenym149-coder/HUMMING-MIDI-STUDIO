# HMS — Technology & Licensing Assessment

**Review date:** 2026-11-28  
**Status:** Initial desk research; no third-party dependency adopted by this document.

## Selection principles
- Keep the canonical musical model independent of UI, DAW, and plugin SDKs.
- Prefer permissive licenses for the initial implementation where technically reasonable.
- Separate research tools from shipped runtime dependencies.
- Benchmark on humming-specific material before selecting a pitch estimator.

## Candidate comparison

| Area | Candidate | Strengths | Risks / constraints | HMS disposition |
|---|---|---|---|---|
| Native core | C++17 | Matches historical prototype language level; broad compiler support; suitable for deterministic DSP | Requires disciplined interfaces and tests | Preferred baseline for first native core; confirm toolchain in implementation spike |
| Plugin framework | JUCE 8/9 | Mature cross-platform audio/plugin framework | JUCE modules are dual-licensed AGPLv3/commercial; commercial distribution may require paid license or AGPL compliance | Do not make JUCE a mandatory core dependency; revisit only with explicit license/business decision |
| Plugin SDK | Steinberg VST3 SDK 3.8+ | Official VST3 API; current SDK is MIT-licensed | VST3 is only an adapter; track SDK version and trademark/logo guidance | Preferred candidate for later thin VST3 adapter; not needed for offline slice |
| JSON parse/serialize | nlohmann/json v3.12.0 | Header-only C++ JSON library; MIT; C++17 support; official release includes pinned single-header and include archive checksums | No JSON Schema validator is included; adds a third-party header to the core; exact vendoring/package strategy and security/update policy still needed | Candidate for UMEM serialization adapter; project-owned validators enforce UMEM invariants; not adopted |
| Audio capture | miniaudio | C library, cross-platform backends, public-domain or MIT No Attribution option | Capture/device layer only; not a transcription engine | Candidate for later capture adapter; not needed for offline file-only slice |
| Pitch comparator | librosa pYIN 1.0.1 | ISC license; probabilistic F0 and voicing output; useful offline comparator | Python/NumPy/Numba and other transitive packages; research environment must be recorded; voicing probability must be interpreted explicitly | Synthetic 1.0.1 comparison completed; evaluation-only, no native runtime dependency; human corpus comparison pending |
| CREPE comparator | crepe-predictor 0.2.0 / ONNX tiny | MIT-licensed wrapper; ONNX Runtime inference with NumPy/SciPy; tiny checkpoint is ~2.0 MB and SHA-256 checked by package | Only tiny capacity tested; checkpoint provenance and upstream training-dataset licensing still need independent review; Python/ONNX Runtime are research-only | Synthetic comparator passed; no runtime adoption; evaluate only on consented corpus and quarter-tone tests |
| Pitch baseline | Independently authored YIN-family estimator | Small footprint; transparent; preserves raw F0 and diagnostics; no third-party runtime dependency | Must be independently implemented/tested; vulnerable to weak fundamentals, octave errors, breathy/noisy humming and transitions | Preferred baseline experiment, not yet accepted as final estimator |
| Offline reference | librosa YIN/pYIN | pYIN combines YIN candidate probabilities with Viterbi decoding and voicing estimates | Python/NumPy stack heavier than native runtime | Evaluation comparator only initially |
| Pitch alternative | CREPE | Learned F0 estimator; project packaging states MIT | TensorFlow/model runtime, compute footprint, domain bias, model-weight provenance | Evaluation-only candidate; not selected for first production dependency |
| Pitch alternative | aubio | Mature library with pitch and onset algorithms | GPL-3.0-or-later may impose copyleft obligations on distributed combined product | Exclude from proprietary-friendly baseline unless licensing strategy accepts GPL |
| General MIR | Essentia | Broad analysis algorithms and pretrained model ecosystem | AGPLv3 for non-commercial use; commercial license required for commercial applications; models separately licensed | Do not adopt in baseline |

## JSON library candidate evidence
- nlohmann/json release v3.12.0 (2025-04-11): https://github.com/nlohmann/json/releases/tag/v3.12.0
- Official MIT license at the same tag: https://github.com/nlohmann/json/blob/v3.12.0/LICENSE.MIT
- Release SHA-256 values: `json.hpp` = `aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63`; `include.zip` = `b8cb0ef2dd7f57f18933997c9934bb1fa962594f701cd5a8d3c2c80541559372`.
- Proposed role: parse/serialize only; UMEM invariants remain project-owned validation logic. No package or source file has been added to HMS.

## Evidence references
- JUCE licensing: https://github.com/juce-framework/JUCE/blob/master/LICENSE.md
- Steinberg VST 3 licensing: https://steinbergmedia.github.io/vst3_dev_portal/pages/VST%2B3%2BLicensing/VST3%2BLicense
- VST3 SDK: https://github.com/steinbergmedia/vst3sdk
- miniaudio: https://miniaud.io/
- librosa pYIN: https://librosa.org/doc/latest/generated/librosa.pyin.html
- librosa 0.11.0 release/license: https://github.com/librosa/librosa/releases/tag/0.11.0 ; https://github.com/librosa/librosa/blob/0.11.0/LICENSE.md
- librosa 1.0.1 release: https://github.com/librosa/librosa/releases/tag/1.0.1
- librosa license: https://github.com/librosa/librosa/blob/main/LICENSE.md
- aubio: https://github.com/aubio/aubio
- Essentia licensing: https://essentia.upf.edu/licensing_information.html
- CREPE: https://github.com/marl/crepe
- nlohmann/json v3.12.0: https://github.com/nlohmann/json/releases/tag/v3.12.0

Re-check exact release/tag, bundled files, model weights, transitive dependencies, and notices before adding or distributing any artifact.

## Preliminary architecture recommendation
- Keep HMS core in standard C++ with no JUCE dependency.
- First slice is an offline command-line/testable pipeline, not a plugin.
- Implement an independently-authored YIN-family baseline behind a replaceable F0 interface.
- Use librosa pYIN and CREPE as optional offline comparators in a separate evaluation environment.
- Keep audio decoding behind an adapter. WAV PCM support is sufficient for the first controlled slice.
- Defer microphone capture and miniaudio until live capture is scheduled.
- Defer VST3 SDK integration until the offline engine and UMEM contract are stable.

## Open checks
- Confirm Windows compiler/toolchain and CI availability.
- Compare YIN, pYIN 1.0.1, and CREPE tiny on identical consented humming fixtures and quarter-tone cases; synthetic pYIN/CREPE baselines are now recorded.
- Measure octave error, voiced/unvoiced behavior, pitch deviation, note boundaries, runtime, and memory.
- Inspect exact licenses for model weights, datasets, and transitive libraries.
- Verify FL Studio only when an actual adapter exists.

## Decision status
No dependency is adopted by this assessment. Formal adoption requires an ADR and reproducible build/test evidence.
