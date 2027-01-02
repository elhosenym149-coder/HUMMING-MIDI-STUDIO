# HMS Locked Composition Variation Engine

**Status:** Experimental offline accompaniment-variation core; not yet connected to the Studio Regenerate button or UI state store.

## Purpose

Create repeatable new accompaniment candidates while retaining the user's locked source melody, maqam, tonic, register, tempo and meter. The first implementation varies chord progression and/or independent counter-melody only.

## Behavior

- Candidate seed is derived deterministically from a base seed and candidate index.
- Harmony and counter-line generation reuse the existing HarmonyProgressionGenerator and CounterMelodyGenerator.
- The original melody is copied unchanged into the candidate.
- Chord progression and counter-melody may each be locked and reused exactly.
- Any attempt to unlock a dimension this version cannot regenerate returns failure rather than silently changing the brief.
- The work is an offline worker operation and must not run inside the real-time audio callback.

## Current limitations

The first version does not regenerate lead melodies, tempo, meter, maqam or register. It does not yet maintain candidate history, A/B comparison, UI lock controls, undo, or project persistence. These belong to the Studio integration layer and later composition engines.
