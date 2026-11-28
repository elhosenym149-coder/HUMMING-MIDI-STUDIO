# HMS — Experimental Note Hypothesis Segmentation

**Status:** Isolated research prototype; not a production event inference engine and not UMEM/MIDI output.

## Purpose
Test the next layer after pitch tracking: grouping voiced trajectory frames into provisional note hypotheses while retaining the underlying continuous pitch curve.

## Current method
- Input: experimental YIN trajectory JSON.
- Group voiced frames into runs.
- Merge short unvoiced gaps up to a configurable threshold (default 30 ms).
- Require a minimum voiced-frame count (default 3).
- Output provisional hypotheses with approximate start/end nanoseconds, median F0, median cents relative to A4, confidence summary, source sample span, and the per-frame pitch curve.

## Explicit limitations
- Boundaries are frame-window approximations, not refined acoustic onset/offset locations.
- This baseline splits only across sufficiently long unvoiced gaps.
- It does not split legato note changes with no silence.
- It does not infer velocity, articulation, maqam, or MIDI.
- Output is deliberately labeled `uncommitted_hypothesis`; it is not a committed UMEM event.

## Synthetic validation targets
- Two-note phrase separated by silence → two hypotheses near 220 Hz and 330 Hz.
- Continuous ascending glide → one hypothesis with an ascending pitch curve.
- Vibrato → one hypothesis retaining the expressive pitch curve.
- Silence → zero hypotheses.

Integration tests run through `tools/test_yin_probe.py` after the C++ YIN probe generates trajectory JSON. Passing synthetic tests would validate only this narrow segmentation behavior, not human-humming note transcription.
