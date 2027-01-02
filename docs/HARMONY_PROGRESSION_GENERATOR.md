# HMS Harmony Progression Generator

**Status:** Experimental rule-based C++ core; not yet connected to Studio controls or reviewed knowledge retrieval.

## Purpose

Create phrase-level chord candidates from a melody and a selected maqam/scale. The output uses the existing `ArrangementHarmonySegment` contract and is consumed by `MultiInstrumentArrangementEngine`; it does not introduce another MIDI writer.

## Inputs

- source melody notes and their timing;
- tonic MIDI reference;
- ordered scale degrees in cents (quarter-tone degrees supported);
- chord-window duration;
- allowed chord-root register;
- three to five chord tones;
- deterministic seed.

## Current behavior

For each populated time window, the generator:
1. creates candidate roots from every supplied scale degree across octaves that fit the selected root register;
2. builds stacked-third scale voicings using the selected scale's degree sequence;
3. preserves microtonal cents offsets in the existing harmony-segment representation;
4. scores candidates by melody-tone compatibility, root movement and tonic preference at the final cadence;
5. deterministically selects among the highest-ranked candidates;
6. emits phrase-level segments that can drive chordal, pad or arpeggio roles in the existing arrangement engine.

## Limitations

- This is a first candidate generator, not a complete maqam-specific harmonic theory.
- Stacked thirds are only a baseline voicing vocabulary; many maqamat and regional styles require non-tertian or drone-based harmony.
- It does not yet infer chord functions, modal cadences, jins transitions, harmonic rhythm from style, instrument-specific playable voicings, or reviewed knowledge-pack examples.
- Chord labels/qualities are not asserted because the same interval collection can function differently by maqam and context.
- Expert review and listening tests are required before production claims.

The next stage should add configurable maqam-aware chord vocabularies and progression grammars from approved Knowledge Packs, then optimize voicings for each instrument profile.
