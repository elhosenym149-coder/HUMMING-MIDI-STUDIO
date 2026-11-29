# HMS — Experimental Note Hypothesis Segmentation

**Status:** Isolated research prototype. A legato pitch-step heuristic is being evaluated in a fresh branch; it is not yet merged or verified by CI. Not a production event inference engine and not UMEM/MIDI output.

## Purpose
Test the next layer after pitch tracking: grouping voiced trajectory frames into provisional note hypotheses while retaining the underlying continuous pitch curve.

## Current method
- Input: experimental YIN trajectory JSON.
- Group voiced frames into runs and merge short unvoiced gaps up to a configurable threshold (default 30 ms).
- Detect a sustained local-median pitch step without silence using a configurable 40-cent threshold and three-frame context; this is a research heuristic, not a trained note-boundary model.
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
- Abrupt legato pitch step without silence → two hypotheses near 220 Hz and 330 Hz.
- Vibrato → one hypothesis retaining the expressive pitch curve.
- Silence → zero hypotheses.

Integration tests run through `tools/test_yin_probe.py` after the C++ YIN probe generates trajectory JSON. Successful run: https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/46179048094. This validates only the narrow synthetic segmentation behavior, not human-humming note transcription.
