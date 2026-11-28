# HMS — Experimental Pipeline Report

**Review date:** 2026-11-28  
**Status:** Synthetic experimental chain passes Windows and Ubuntu CI. This is not a production release.

## Executed chain

```text
Synthetic PCM16 WAV
    → C++17 experimental WAV reader
    → independent YIN-family F0 estimator
    → frame-level pitch trajectory JSON
    → Python gap-based note-hypothesis segmenter
    → Python MIDI 1.0 Type 0 projection
    → independent MIDI parse-back checks
```

The C++ pitch estimator and WAV reader are isolated under `experiments/yin_baseline/`. Python utilities are research/test tools. The chain does not use UMEM and does not claim production architecture completion.

## Cross-platform evidence

Successful full run: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46179218283

- Windows Server 2025 / MSVC 19.52.37029.0 / CMake 4.5.0 / Python 3.12.10.
- Ubuntu 26.04 / GNU 15.2.0 / CMake 4.5.1 / Python 3.12.16.
- C++ build, CTest, deterministic fixture generation, pitch trajectory, note hypothesis segmentation, MIDI export, and independent MIDI parse-back all passed on both platforms.

## Pitch estimator results on deterministic synthetic WAVs

| Fixture | Median F0 | Absolute error | Voiced frames |
|---|---:|---:|---:|
| 220 Hz sine | 220.001055 Hz | 0.008302 cents | 83/83 |
| 440 Hz sine | 440.018874 Hz | 0.074262 cents | 83/83 |
| Harmonic-rich 220 Hz | 220.001065 Hz | 0.008384 cents | 83/83 |
| Silence | — | — | 0/83 |
| Seeded low-level noise | — | — | 0/83 |

Additional tests verify an ascending glide and vibrato remain in continuous pitch trajectories, and that malformed WAV, stereo PCM16, and mono PCM8 inputs are rejected. The experimental trajectory now records estimator identity/parameters, fixture ID, the analysis-window start timestamp, and a separate nominal window-center pitch-reference timestamp. The synthetic annotation generator writes a sidecar with the same timing convention plus fixture and annotation SHA-256 hashes. These latest metadata and test changes are committed but remain pending a fresh Windows/Ubuntu CI run.

## Note hypotheses and MIDI projection

The synthetic two-note phrase is segmented into two uncommitted note hypotheses:
- 220 Hz → MIDI key 57 (A3), tick 0–368.
- 330 Hz → MIDI key 64 (E4), tick 502–903.

MIDI settings: Type 0, one track, 120 BPM, PPQ 480. Nearest-semitone projection errors were approximately -0.008 cents and -1.985 cents. The exporter includes a loss report and does not modify the input hypotheses.

## pYIN research

An exploratory comparison with librosa 0.11.0 is documented in [PYIN_EXPLORATORY_COMPARISON.md](PYIN_EXPLORATORY_COMPARISON.md). The current upstream 1.0.1 release has not yet been benchmarked. CREPE comparison and real-humming evaluation remain pending.

## What this does not prove
- Human humming transcription accuracy.
- Robustness across voices, registers, microphones, rooms, breathiness, and expressive styles.
- Reliable legato note segmentation or refined onset/offset timing.
- UMEM integration or a frozen event contract. The draft semantic validator has been expanded, but the draft is not frozen and the latest negative tests have not yet passed CI.
- Microtonal MIDI expression, pitch bend, MPE, or maqam-aware output.
- Live performance, latency, or CPU budgets.
- FL Studio import/playback or any DAW compatibility.

## Production blockers
1. Review/freeze UMEM v0.2 through an explicit ADR and full schema/semantic tests.
2. Reacquire the historical prototype archive and record its SHA-256; it was not found in the current conversation files or searched Library results.
3. Build a consented and annotated human-humming corpus; define thresholds from measured baselines.
4. Complete exact-version/transitive license review for any dependencies/models to be adopted.
5. Implement the production native core and UMEM-based MIDI adapter; test in FL Studio.

**Conclusion:** HMS now has a reproducible synthetic proof-of-concept from WAV input to MIDI bytes. The next engineering milestone is not to call this production-ready; it is to stabilize UMEM and validate the estimator/segmentation on real consented humming before promoting any experimental module.
