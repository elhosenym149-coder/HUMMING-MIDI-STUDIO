# HMS Maqam MIDI Transformer

**Status:** Experimental non-destructive C++ transformation core; not yet connected to Studio UI or the Knowledge Pack retrieval engine.

## Supported operation

The first implementation transforms a source MIDI note sequence into a selected scale/maqam using:
- tonic MIDI reference;
- scale degrees expressed in cents, including quarter-tone degrees;
- output register limits;
- maximum allowed pitch adjustment;
- optional target-melody anchor alignment.

When target alignment is enabled, the first source note is globally transposed to the first target-melody note before scale mapping. This preserves the source phrase's interval relationships as a starting point, then maps notes to the selected scale. It is not yet full phrase-by-phrase contour matching.

## Non-destructive guarantees

- Source notes are never modified.
- Output is a separate note vector.
- Sample position, duration, velocity, articulation and confidence are retained.
- Only pitch is transformed.
- Notes exceeding the maximum adjustment or target register are counted and omitted, not silently forced.
- Invalid input clears the output and returns failure.

## Current limitations

This is a first deterministic pitch mapper. It does not yet:
- parse and rewrite complete Standard MIDI Files itself;
- transform chord progressions with role-aware voice leading;
- perform local phrase alignment or dynamic time warping;
- infer maqam from pitch bends/MPE or resolve ambiguous tuning;
- apply style-specific ornamentation or reviewed knowledge-pack rules;
- offer a UI preview/diff or one-click undo in Studio.

The next integration step is to connect this note-level transformation to the MIDI import/export pipeline, preserve source snapshots, and expose a preview with per-note change reasons before committing the transformed take.
