# HMS Instrument Icon & Profile Catalog

**Status:** Selector UI scaffold added; recognition, technique decoding, profile-aware MIDI generation and DAW project inspection remain implementation work.

Icons are Unicode pictograms in the VSTGUI option menu. They are visual labels, not claims that the related inference engine is complete. If a host/font cannot render a pictogram, the instrument name remains authoritative.

## Selection behavior
- **Auto / infer role:** rank hypotheses with confidence and alternatives; never silently treat a weak guess as fact.
- **Explicit instrument:** use the chosen instrument as a prior/profile, not as permission to invent unobserved articulations.
- **Custom profile:** user-defined range, polyphony, tuning, articulation vocabulary, MIDI expression and library mapping.
- **Existing DAW track:** destination selection is separate from instrument inference. Track/plugin/patch identity is an observed fact; role/family inference is displayed separately.
- Performance Input and Target Instrument selectors are persisted VST parameters, but they are currently intent labels only: neither changes the audio analysis path. The UI states this explicitly. The active engine remains monophonic pitch tracking; instrument imitation, beatboxing, polyphonic reconstruction and profile-specific technique decoding are not implemented in this build.

## Initial selector taxonomy

| Icon | Instrument / role | Family | Planned performance vocabulary |
|---|---|---|---|
| 🔎 | Auto / infer role | Recognition | ranked hypotheses, confidence, alternatives |
| 🎤 | Lead voice | Voice | syllable/onset, vibrato, portamento |
| 🎸 | Acoustic / electric / classical guitar | Plucked strings | pick attacks, bends, slides, hammer-ons, pull-offs, chords |
| 🎸 | Bass guitar / acoustic bass / synth bass | Bass | low-register tracking, groove, slides, repeated notes |
| 🎹 | Piano / electric piano | Keys | polyphonic onsets, voicings, sustain, velocity |
| 🎛 | Organ / synthesizer | Electronic keys | sustained notes, layers, modulation, patch metadata |
| 🎻 | Violin / viola / cello / double bass / string section | Bowed strings | bow changes, legato, vibrato, tremolo, solo/section distinction |
| 🪈 | Flute / piccolo / clarinet / oboe / bassoon | Woodwinds | breath phrasing, tonguing, legato, register |
| 🎷 | Saxophone | Woodwinds | tonguing, bends, vibrato, breath phrases |
| 🎺 | Trumpet / trombone / French horn / tuba | Brass | tonguing, slurs, breath, mutes where metadata exists |
| 🪕 | Oud / qanun / ney / nay / kawala | Arabic & regional instruments | reviewed ornaments, microtonal tuning, tremolo/plucks or breath |
| 🪕 | Buzuq / saz / bağlama / sitar / harp / mandolin / banjo | Plucked strings | picking, tremolo, slides, open strings, profile-specific range |
| 🥁 | Drum kit | Drum set | kick/snare/hat/cymbal/tom classification, accents, fills |
| 🥁 | Darbuka / tabla / riq / frame drum / hand percussion | Percussion | stroke vocabulary, rolls, accents, subdivisions, iqa'at hypotheses |
| 🎼 | Chord accompaniment | Arrangement role | chord candidates, voicing, rhythm, separate generated layer |
| 🎛 | Custom instrument profile | User-defined | user-authored range, articulations and MIDI map |

The machine-readable profile templates are maintained at [`config/instruments/instrument_profiles.json`](../config/instruments/instrument_profiles.json). The JSON registry currently contains 44 IDs aligned with the first selector list. Entries intentionally leave pitch ranges and source evidence unset until reviewed references and annotated test material are available. Vocabulary fields are planned technique categories, not enabled detectors.\n\n## Profile dimensions
Each versioned profile should declare, where known:
1. Family, subtype, aliases, icon key and localized display names.
2. Pitch range, preferred register, tuning, microtonal capability and transposition.
3. Monophonic/polyphonic behavior, maximum polyphony and playable voicings.
4. Attack, sustain, release, decay and phrase/rest behavior.
5. Articulation vocabulary and technique detectors, marked supported / experimental / unavailable.
6. MIDI projection: note, velocity, pitch bend, CC, channel/MPE policy, keyswitches and articulation lanes.
7. Library identity: plugin, patch, solo/ensemble/section/multi status, range and keyswitch metadata, with provenance.
8. Evidence: source, corpus, reviewer, calibrated confidence, profile version and limitations.

## Recognition and continuation contract
1. Scan only through a supported DAW scripting/host bridge and with user permission.
2. Present track rows with a track-type icon, exact DAW track name, plugin/patch if exposed, inferred instrument/role, confidence and available range/articulation metadata.
3. Let the user select one destination track and optionally several context tracks.
4. Continue the selected track's register, role, groove, articulation and phrase context.
5. Preserve existing regions and notes. Preview and explicit confirmation are required before writing; provide undo or a reversible MIDI clip operation.
6. If the host does not expose track metadata, allow manual instrument/track selection and MIDI export/import; never claim an automatic scan succeeded.
7. Distinguish observed arrangement facts from inferred musical interpretations and generated accompaniment.

## Delivery gates
- Gate A: selector values persist through save/reopen and UI tags bind to controller parameters.
- Gate B: each family has reviewed profile data and annotated fixtures.
- Gate C: inference is benchmarked per family and unsupported techniques are surfaced honestly.
- Gate D: DAW adapter proves read-only track inventory and selected-track MIDI continuation in a real project.
- Gate E: library metadata mapping is verified against supported plugins/formats.


## Global taxonomy direction (2026-12-25)

The 44 IDs in the initial JSON registry are **starter selector entries**, not the full instrument universe and not a product limit. The long-term HMS taxonomy must remain open-ended and cover instruments across world music traditions, historical periods and modern electronic production.

Extend the registry in layers:
1. **Family** — voice, plucked strings, bowed strings, struck/keyboard, woodwind, brass, percussion, electronic/sampled, hybrid and future/custom.
2. **Instrument and regional variant** — preserve local names, transliterations, aliases and alternate spellings; do not collapse distinct instruments merely because they share a broad family.
3. **Performance model** — monophonic/polyphonic behavior, range, tuning, transposition, articulation vocabulary, expression controls and playable constraints.
4. **Capability evidence** — separate detection, transcription, technique recognition, expression extraction, arrangement generation and playback validation.
5. **Library/patch mapping** — plugin, patch, articulation/keyswitch and provenance metadata only when actually exposed and verified.

The taxonomy must be extensible without a fixed maximum. Add missing instruments as researched profiles, not as unverified promises. Regional and traditional instruments are first-class entries, not aliases forced into Western orchestral categories. Electronic instruments and user-designed synthesis patches are also in scope.

## Initial release truth-in-labeling

The first experimental VST build does not support all listed instruments as independent recognition/reconstruction engines. The current Performance Input and Target Instrument selectors are persisted intent/UI scaffolding; they do not yet switch the analysis engine into a specialized guitar, piano, oud, ney, drum or other instrument recognizer. The active live analysis path is monophonic pitch tracking. Treat profile templates and technique vocabulary as planned metadata until a detector and its tests exist.
