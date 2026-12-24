# HMS Offline Pitch-to-Hypothesis Pipeline

**Status:** Experimental executable pipeline; not a production transcription claim.

This pipeline joins the versioned multi-estimator pitch consensus output to HMS's existing note-hypothesis segmenter. It preserves continuous cents, per-frame confidence, estimator agreement, and raw model observations. It does not quantize to equal temperament, infer maqam, or commit UMEM events.

## Stages

1. Pitch backends or external tools produce independent trajectories in `hms.pitch_observations.v1`.
2. `tools/hms_pitch_consensus.py` aligns the trajectories and fuses voiced pitch in cents.
3. `tools/hms_consensus_to_hypotheses.py` converts the consensus frames into the existing experimental note-hypothesis representation.
4. The resulting hypotheses can be inspected or passed to the existing experimental MIDI projection tool. That MIDI projection is currently lossy and does not preserve pitch curves.

## Commands

Create consensus:

```bash
python -m tools.hms_pitch_consensus \
  --input observations.json \
  --output consensus.json
```

Convert consensus to note hypotheses. The audio importer must supply the exact source sample rate and sample count; frame size must match the pitch analysis window:

```bash
python -m tools.hms_consensus_to_hypotheses \
  --consensus-json consensus.json \
  --sample-rate-hz 48000 \
  --sample-count 480000 \
  --frame-size-samples 2048 \
  --output hypotheses.json
```

The defaults require three voiced frames per hypothesis and allow a 30 ms unvoiced gap. Both can be changed with `--minimum-voiced-frames` and `--max-unvoiced-gap-ms`.

## Input and timing rules

- Consensus input must declare `schema_version: hms.pitch_consensus.v1`.
- Frame timestamps are strictly increasing nanoseconds on the source timeline.
- Voiced frames require positive finite `f0_hz`; unvoiced frames require `f0_hz: null`.
- `sample_rate_hz`, `sample_count`, and `frame_size_samples` are mandatory positive integers. They are never guessed from the pitch frames.
- Frames are mapped to source sample positions using their timestamps. A frame outside the source duration is rejected.
- Per-frame `model_count`, `pitch_spread_cents`, and raw `observations` are carried into each hypothesis pitch-curve point when present.

## Known limitations

- Current segmentation groups voiced runs separated by silence; it does not split legato note changes within a continuous voiced run.
- Note boundaries are frame-window approximations, not acoustic onset/offset estimates.
- The audio-file importer and model adapters are not yet connected as one user-facing workflow.
- Hypotheses remain uncommitted. UMEM schema/contract freeze is separate work.
- The existing experimental MIDI exporter rounds each hypothesis to one equal-tempered key and reports loss; it does not export the retained pitch curve, quarter-tone bends, or MPE.

## Tests

```bash
python -m unittest tests/test_hms_pitch_consensus.py tests/test_hms_consensus_to_hypotheses.py -v
```

The same tests run in the VST3 CI workflow. CI success proves the code and synthetic contracts tested by that workflow, not real-world humming accuracy or DAW compatibility.
