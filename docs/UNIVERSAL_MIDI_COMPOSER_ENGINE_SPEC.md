# HMS — Universal MIDI Composer & Transformer Engine

**Status:** Proposed product and engineering specification; not an implementation claim.  
**Target:** HMS Studio companion + shared HMS core; optional compact VST controls.  
**Knowledge source:** Versioned, reviewed knowledge packs exported from `maqam-stream-ai`, plus licensed free MIDI collections and user-selected MIDI folders.  
**Canonical boundary:** HMS UMEM / versioned composition-plan contract.  
**Design principle:** Reuse the existing HMS performance and arrangement foundations; do not create a second unrelated MIDI engine.

## 1. Product definition

HMS grows from a humming-to-MIDI performer into a **Universal MIDI Composer & Transformer** for all instrument families. The existing humming/singing/instrument-imitation/drawing pipeline remains a first-class way to create a source melody. The same downstream composition engine must also accept an imported MIDI file, a manually drawn phrase, or an edited HMS phrase.

The engine has two complementary jobs:

1. **Compose:** create editable MIDI parts for a chosen instrument/role from a source melody, a musical brief, or a combination of both.
2. **Transform:** take existing MIDI material and adapt it to a selected maqam/tonic, register, target melody, style, instrument profile, or arrangement role while preserving the aspects the user chooses to lock.

The long-term instrument scope is open-ended: acoustic, electric, electronic, sampled, synthesized, regional, folk, orchestral, contemporary, hybrid, ensemble and user-defined instruments. Universal scope is a product target, not a claim that every instrument is already supported.

## 2. Reuse the existing HMS engine

The feature must extend, not replace, the code already present in the active HMS development line:

- Voice-to-MIDI and pitch-contour capture remain source-performance engines.
- `PerformanceEvent` / UMEM-compatible events remain the common expressive event representation.
- `InstrumentProfile` and the extensible instrument registry constrain register, transposition, polyphony, articulation, tuning and MIDI output.
- `MultiInstrumentArrangementEngine` remains the first arrangement-generation implementation to harden and expand.
- `MultiTrackMidiProjector` and `StandardMidiFileWriter` remain the MIDI projection/export path, with explicit handling for channel-wide pitch bend and future MPE.
- Existing groove generation is a starter foundation. It must be replaced or expanded through reviewed rhythm knowledge, not marketed as a complete regional rhythm corpus.

Do not build a parallel chord/MIDI writer or duplicate the current arrangement engine. First define stable contracts around the existing code, add missing capabilities behind those contracts, and connect the result to the Studio UI through worker-thread jobs.

## 3. Knowledge engine and free MIDI library ingestion

**Implemented foundations (separate feature branches):** HMS has a v1 manifest schema and validator enforcing provenance, review state and explicit license/production-use gates; it also has a read-only MIDI content indexer for user-selected files/folders, with hashes, track/note/rhythm summaries, tempo/meter metadata and duplicate detection. See [Knowledge Pack Manifest v1](KNOWLEDGE_PACK_FORMAT.md) and [MIDI Knowledge Library Indexer](MIDI_KNOWLEDGE_LIBRARY_INDEXER.md). These tools are not yet connected to a local runtime index, retrieval engine or VST UI.

### 3.1 Knowledge source integration

The musical knowledge being built in `maqam-stream-ai` is the primary structured knowledge source for this capability. HMS should consume it through a **versioned Knowledge Pack adapter**. The target is a self-contained local knowledge engine in HMS after import; ordinary composition must not require a network connection or a live dependency on the other repository.

The adapter may import/export versioned packs containing:
- genre/style profiles and style descriptors;
- meter, rhythm/iqa' patterns, subdivisions, accents, groove variants and fills;
- instrument-family performance patterns and role behavior;
- melody/phrase grammars and contour constraints;
- maqam, tonic, tuning variants, ajnas, degree/cents data, sayr/cadence/ornament records where sourced and reviewed;
- chord vocabulary, progression profiles, voicing rules and bass movement patterns;
- arrangement templates, section roles, instrumentation and transitions;
- provenance, source/license, confidence, review state, schema version and source commit.

Preserve source IDs, provenance, license metadata, review status and unknown fields. Only records explicitly marked eligible by the source policy may influence production suggestions. Research-only or disputed material remains searchable as research and must not silently become a rule. A pack version mismatch or missing knowledge must produce a visible warning and a safe fallback.

This is selective, versioned data/contract reuse. Do not copy an entire external runtime, introduce a mandatory runtime dependency on `maqam-stream-ai`, or silently transfer third-party code, models, samples or licenses. Any future code-level reuse requires a separate dependency/license review and an explicit decision.

### 3.2 Free MIDI collection/library manager

HMS Studio needs a local **MIDI Knowledge Library** that can import:
- free MIDI collections from documented original sources with compatible licenses;
- user-selected folders and individual `.mid` / `.midi` files;
- MIDI files included in approved knowledge packs;
- user-created or HMS-generated MIDI patterns.

The importer must inspect MIDI contents, not trust filenames alone. Extract only what can be supported by the file:
- tempo and tempo changes, time signature and bar structure;
- track names, channels, program changes and percussion-channel hints;
- note ranges, note density, durations, velocities, rests and repeated motifs;
- rhythmic grids, swing candidates, phrase boundaries and pattern repetitions;
- chord/progression candidates and voice-leading relationships, marked with confidence;
- likely instrument/role and style candidates, never as certain facts without evidence.

For maqam/key detection from MIDI, distinguish equal-tempered pitch-class evidence from microtonal pitch-bend/expression evidence. Report multiple candidates and confidence where ambiguous. A MIDI file's embedded key signature is metadata, not proof that all notes follow that key or maqam.

Library rules:
- retain the original file unchanged and store an indexed/normalized derivative separately;
- hash files, detect duplicates, record source URL/path, retrieval date and license;
- reject or quarantine corrupt, unsupported, unlicensed or unclear-rights material;
- never scrape around access controls or infer a license from a download being free;
- support rescan, manual tags, correction, removal from the index and provenance inspection;
- let users choose whether a folder is scanned; do not scan arbitrary disks.

### 3.3 Knowledge retrieval

The composer queries the local knowledge index using the task brief: style/genre, maqam/tonic, meter/tempo, source melody, instrument family/role, register, section, rhythmic density and desired variation. Retrieval returns candidate patterns with provenance and suitability evidence. It must not simply paste a random MIDI loop: the engine analyzes the candidate, adapts it to the current phrase and constraints, and preserves a link to the source pattern.

**Implemented experimental core slice:** `CounterMelodyGenerator` now creates a separate maqam-constrained line from scale-degree cents and optional chord segments, with deterministic candidate selection, register/interval constraints and contrary-motion scoring. Explicit counter-line notes flow through the existing `MultiInstrumentArrangementEngine`; the old octave-up fallback remains for compatibility. See [Counter-Melody Generator](COUNTER_MELODY_GENERATOR.md). This is a tested rule-based foundation, not a complete style-aware composer or production-ready musical model.

**Implemented experimental chord foundation:** `HarmonyProgressionGenerator` creates deterministic, maqam-scale-derived chord candidates per populated phrase window, searches a configured root register, scores melody compatibility and root movement, and preserves cents offsets in the existing `ArrangementHarmonySegment` contract. Its output is consumed by the existing arrangement engine. It remains a rule-based baseline: non-tertian maqam harmony, style grammar, reviewed Knowledge Pack retrieval and instrument-specific voicing optimization are not yet implemented. See [Harmony Progression Generator](HARMONY_PROGRESSION_GENERATOR.md).

**Implemented experimental MIDI-transform foundation:** `MaqamMidiTransformer` maps note sequences to a selected cents-based scale/maqam while preserving timing, duration, velocity, articulation and confidence in a separate output vector. It supports an optional global first-note alignment to a target melody, output-register limits and a maximum pitch-adjustment gate. This is a note-level mapper, not yet a complete SMF import/export transformer or phrase-aware voice-leading engine. See [Maqam MIDI Transformer](MAQAM_MIDI_TRANSFORMER.md).

**Implemented experimental Regenerate foundation:** `CompositionVariationEngine` creates deterministic accompaniment candidates while preserving the source melody, maqam, tonic, register, tempo and meter constraints. It reuses the chord-progression and counter-melody generators and supports locking either generated layer. Unsupported unlock requests fail safely. Candidate history, A/B UI, persistence and lead/tempo/meter regeneration remain future integration work. See [Locked Composition Variation Engine](LOCKED_COMPOSITION_VARIATION_ENGINE.md).

**Implemented experimental end-to-end composition slice:** `UniversalMidiCompositionPipeline` connects melody input, chord progression, independent counter-melody, lead/chord/bass/percussion arrangement lanes, instrument-aware MIDI projection and Type-1 SMF byte encoding. It reuses the existing arrangement, projector and writer paths and runs off the audio thread. It currently uses rule-based generators and is not yet connected to Studio UI, MIDI import, or local Knowledge Pack retrieval. See [Universal MIDI Composition Pipeline](UNIVERSAL_MIDI_COMPOSITION_PIPELINE.md).

**Implemented MIDI import foundation:** `StandardMidiFileReader` parses SMF Type 0/1 with PPQN timing, track/channel/program metadata, note events, tempo changes, time signatures and raw pitch-bend events. It converts ticks to sample positions using the tempo map and keeps tracks separate for explicit melody selection. It is not yet connected to a UI file picker or full MPE/sustain decoding. See [Standard MIDI File Reader](STANDARD_MIDI_FILE_READER.md).

**Implemented imported-MIDI workflow foundation:** `MidiImportCompositionWorkflow` decodes a Standard MIDI File, requires explicit track selection, optionally applies the maqam transformer, then passes the selected line through the end-to-end composition pipeline and returns a new Type-1 MIDI byte buffer. Source data is not changed. This first adapter composes from one selected note track and does not preserve every original track/controller in the new output. See [MIDI Import Composition Workflow](MIDI_IMPORT_COMPOSITION_WORKFLOW.md).

**Implemented local MIDI retrieval foundation:** `midi_knowledge_retriever.py` searches content-based index records by role candidate, tempo, meter, pitch range and note count, rechecks source SHA-256 and enforces a separate explicit license/review registry before returning production-eligible matches. Research-only results remain marked non-production. It currently retrieves ranked source-track references, not full pattern note data or Knowledge Pack grammar. See [Local MIDI Pattern Retrieval](LOCAL_MIDI_PATTERN_RETRIEVAL.md).

**Implemented experimental runnable CLI:** `hms-midi-compose` now provides a command-line path from a selected Standard MIDI File track through optional maqam mapping, chord/counter/bass/percussion generation and Type-1 MIDI export. It uses the local C++ pipeline and does not overwrite existing output files. This is an experimental CLI, not yet the polished Studio UI/installer or DAW integration. See [HMS MIDI Composer CLI](HMS_MIDI_COMPOSER_CLI.md).

## 4. Compose workflow

### 4.1 User inputs

The user can start from:
- a melody hummed/sung or captured from an instrument;
- an imported MIDI melody or chord progression;
- a drawn pitch/time curve;
- a manually entered note/phrase;
- a blank musical brief.

The user may set any subset of:
- maqam/scale/tuning and tonic, or Auto Detect;
- target melody (detected, imported, drawn, or manually edited);
- register/octave/comfortable range;
- tempo, meter, groove and swing;
- genre/style and optional section (intro, verse, chorus, bridge, outro, solo, transition);
- target instrument or instrument family;
- output roles: lead, chord/harmony, independent harmony line/counter-melody, bass, rhythm/percussion, pad, arpeggio, texture or custom role;
- complexity, note density, energy, articulation and variation amount.

Missing inputs are inferred only when evidence supports it; otherwise the UI asks for a selection or presents ranked candidates.

### 4.2 Maqam and melody analysis

The analysis stage returns:
- detected melody notes and continuous pitch, with raw and interpreted versions kept separately;
- candidate maqam/tonic/tuning with confidence and alternatives;
- phrase boundaries, rests, cadence points and strong/weak notes;
- register and pitch range;
- rhythmic/meter/tempo hypotheses;
- uncertainty and warnings.

The user may lock the maqam, tonic, melody, tempo, meter and register before generation. A locked value is a constraint, not a suggestion. Intentional chromatic notes and ornaments may remain when the user chooses expressive mode; the engine must show the reason rather than silently forcing every note into the scale.

### 4.3 Chords and harmony

From the source melody and selected tonal context, generate ranked chord candidates and progressions using reviewed knowledge and explicit harmonic rules. Each chord candidate records:
- root, quality/intervals, inversion and duration;
- cents offsets or tuning interpretation where supported;
- melody compatibility and voice-leading cost;
- source rule/pattern IDs, confidence and warnings.

Generate both:
1. **Chord accompaniment:** playable voicings shaped for the selected instrument/profile.
2. **Independent harmony line:** a melodic counter-line that has its own contour, rhythm, register and phrase logic while remaining compatible with the lead and selected maqam. It must not be a simple octave duplicate or a chord-tone sequence mislabeled as a line.

Generate bass and percussion as independent roles. A role may be disabled or manually locked. Detected source material and generated accompaniment must always remain visually and semantically distinct.

### 4.4 Regenerate / variation action

Provide a clear **Regenerate / Variation** action. It creates another candidate under the same locked constraints:
- keep the selected maqam, tonic, source melody, register limits, tempo/meter and any user-locked chords/notes;
- vary only unlocked dimensions, such as chord inversion/voicing, chord rhythm, bass movement, counter-line contour, groove variant, ornament density, articulation, orchestration or arrangement texture;
- preserve the random seed and generation settings so a candidate can be reproduced;
- provide A/B comparison, candidate history, accept/reject, pin/lock, undo and restore.

The variation amount should range from conservative to adventurous. "Regenerate" must not silently change the melody, maqam, key/tonic, octave/register or other locked choices. Different candidates should be musically distinct, not merely random note substitutions.

## 5. Transform existing MIDI

A dedicated **MIDI Transform** tool accepts a MIDI file, selected track(s), or a phrase copied into HMS. The user chooses one or more transformations:

- fit notes to a selected maqam/scale and tonic;
- adapt the MIDI to a target melody while preserving selected rhythm/contour;
- harmonize a melody or reharmonize existing chord tracks;
- generate or replace a bass line, independent harmony line or percussion role;
- transpose or remap register to an instrument's playable range;
- convert a part to a different instrument performance profile;
- adapt groove, swing, note density, articulation or phrase style;
- preserve original tempo/rhythm while changing pitch, or preserve pitch while changing rhythm, as explicit independent options.

The transform pipeline must:
1. parse and validate the source MIDI;
2. create an immutable source snapshot;
3. analyze tracks, tempo map, meter, notes, expression and candidate musical context;
4. show the proposed changes and warnings before commit;
5. generate a new editable result on a separate take/layer;
6. preserve the original file/track unless the user explicitly replaces it;
7. record which notes/events were kept, moved, added, removed or uncertain.

For target-melody fitting, define the match objective (contour, chord tones, phrase timing, cadence, register and rhythm) and expose the selected priorities. Never claim a perfect match when constraints conflict; report conflicts and offer alternatives.

## 6. Instrument-general generation

The composition engine is instrument-agnostic at its core and profile-driven at its edges. Every output lane uses an instrument profile with evidence-backed declarations for:
- playable and preferred range, transposition and tuning;
- monophonic/polyphonic behavior and polyphony limits;
- role suitability (lead, chords, bass, counter-line, percussion, texture);
- articulation, ornament, attack/release and technique vocabulary;
- pitch bend, MPE, CC, sustain and other expression support;
- percussion note maps and library-specific keyswitches only when verified;
- source provenance, capability status, confidence and profile version.

The architecture must support all instrument families and user-defined profiles. It must not imply that one generic MIDI recipe is equally idiomatic for piano, oud, guitar, ney, orchestral strings, drums and synthesizers. Each family gets a performance model and tests as it is implemented. The first experimental release is limited to the families and roles that have actually passed their tests.

## 7. User-facing Studio surfaces

The full composer and MIDI-library experience belongs primarily in **HMS Studio**, with compact entry points in the VST where appropriate.

### 7.1 Composer workspace
- left: source and musical brief (melody, maqam, tonic, tempo, meter, style);
- center: multi-lane arrangement timeline with piano-roll and phrase blocks;
- right: instrument/role palette, knowledge suggestions and generation controls;
- lower panel: selected track's notes, velocity, expression and microtonal pitch lane.

### 7.2 Harmony Lab
- melody lane with scale/maqam degrees and phrase/cadence markers;
- chord progression lane with voicings/inversions;
- independent harmony/counter-line lane;
- bass and rhythm lanes;
- candidate comparison and Regenerate button.

### 7.3 MIDI Transform
- source MIDI browser and track selector;
- target maqam/tonic, melody, register and instrument controls;
- preserved-versus-changed event preview;
- transform mode and priority controls;
- non-destructive Apply to New Take / Export actions.

### 7.4 MIDI Knowledge Library
- local collections, source/license, tags and indexing status;
- search/filter by genre, instrument/role, meter, tempo, groove, maqam/key candidate and phrase type;
- pattern preview, provenance and confidence;
- import, rescan, exclude and user tag/correction actions.

### 7.5 Visual design and interaction quality

Use the established HMS dark studio design system and vector icon family. The experience must feel like a professional music workstation, not a form full of dropdowns:
- clear visual hierarchy, strong grouping and consistent spacing;
- distinctive, coherent vector icons for compose, transform, harmony, bass, counter-line, rhythm, maqam, library, variation, lock, preview and export;
- color-coded lanes by musical role, with icon + text labels (never color alone);
- recognizable selected/locked/experimental/verified states;
- contextual tooltips, keyboard shortcuts, responsive resizing and undo;
- visible progress/cancel for long scans and generation jobs;
- every enabled control must perform a real action; unavailable capabilities are disabled and explained;
- use actual patch/instrument icons from the profile catalog, not emoji-only final artwork.


### 7.6 Cross-workspace linking and shared musical context

All Studio workspaces use one shared, versioned project/session context rather than isolated copies of settings:
- Selecting a phrase, note, chord, track or time range in Composer highlights the same object in Harmony Lab, MIDI Transform preview and the piano roll.
- Selecting a pattern in the Knowledge Library opens it in a preview and offers **Use in Composer** or **Use as Transform Reference**, carrying its source/license/provenance metadata with it.
- Selecting a maqam/tonic or changing the locked melody updates scale highlighting, chord candidates, counter-line suggestions and transform previews consistently.
- Clicking a chord or harmony-line candidate focuses its lane and reveals the related lead notes, voice-leading explanation and source knowledge records.
- Every generated candidate links back to its brief, seed, knowledge records, instrument profiles and parent candidate; every transformed MIDI result links to its immutable source snapshot and event diff.
- Navigation between these surfaces must preserve the current selection and unsaved edits. Switching workspaces must not silently reset locks, regenerate material or commit a DAW write.
- Actions such as **Open in Piano Roll**, **Compare A/B**, **Use Pattern**, **Transform Selected Track**, **Send to DAW** and **Export MIDI** must be real, tested actions with clear disabled/error states.

## 8. Engine architecture

Source adapters (audio / humming / drawing / MIDI / manual brief)
→ analysis and musical-context hypotheses
→ maqam/tonic and constraint resolver
→ local Knowledge Pack retrieval
→ role-specific composition planner
→ candidate generator and variation manager
→ instrument performance mapper
→ canonical HMS event/arrangement model
→ MIDI projector / Type 1 writer / verified DAW adapter.

Separate these responsibilities:
- **Knowledge ingestion:** package, validate, index, provenance and license.
- **Knowledge retrieval:** find appropriate reviewed patterns and explain why.
- **Composition planner:** decide roles, sections, chord/bass/harmony/rhythm intent.
- **Role engines:** generate independent parts using instrument-aware rules.
- **Constraint resolver:** preserve locked melody, maqam, tonic, register, rhythm and user edits.
- **Variation engine:** deterministic seeds, candidate history and controlled mutation.
- **MIDI transformer:** parse, analyze, map and non-destructively rewrite selected MIDI dimensions.
- **Projection:** translate expressive events into supported MIDI 1.0/MPE behavior with explicit loss reports.

Heavy work runs in cancellable worker jobs, never in the real-time audio callback. Live performer and offline composer share domain contracts but retain different scheduling/performance policies.

## 9. Acceptance criteria

A feature is complete only when the relevant automated and musical tests pass.

- **Knowledge packs:** schema/version validation, provenance and license checks, deterministic import, duplicate detection, unknown-field preservation, and safe behavior for missing/incompatible packs.
- **MIDI library:** original-file immutability, hash/provenance, corrupt-file rejection, content-based indexing, license quarantine and repeatable rescan.
- **Maqam constraints:** tests prove generated/changed notes honor the selected tuning/maqam policy while intentional chromatic/ornamental notes remain representable.
- **Melody lock:** locked source melody is byte/event-equivalent in protected dimensions after accompaniment generation; no accidental rewrite.
- **Harmony:** chord compatibility, inversion/voicing range, voice-leading and independent counter-line tests plus reviewed musical examples.
- **Variation:** fixed seed reproduces a candidate; changed seed/variation settings produce distinct candidates while all locked constraints remain satisfied.
- **Instrument profiles:** range, transposition, polyphony, articulation and expression constraints are tested per supported family.
- **MIDI transformation:** parse/transform/export/parse round trip; event-diff report; source preservation; tempo-map and expression tests.
- **MIDI output:** track names/roles, timing, notes, velocity, pitch expression and supported controllers are verified; unsupported MPE/receiver behavior is reported, never hidden.
- **UI:** screenshot/state tests, keyboard/accessibility checks, and end-to-end action tests prove that every enabled control works.
- **Host:** actual FL Studio verification first; Cubase AI 16 and Ableton Live Lite afterward. CI alone does not prove host routing or sound.

## 10. Delivery phases

1. **Contract and reuse audit:** map existing arrangement/performance/MIDI classes to the proposed composer contract; define Knowledge Pack schema/version and source manifest.
2. **Knowledge library:** ingest approved knowledge packs and licensed/user MIDI collections; build local index and provenance UI.
3. **Tonal context:** maqam/tonic/scale detection candidates, user locks, register and melody constraints.
4. **Harmony foundation:** chord candidates, voicing/inversion and independent harmony-line model.
5. **Role engines:** bass, percussion, pad, arpeggio and instrument-specific performance models.
6. **Variation:** seedable regenerate, locks, candidate history and A/B comparison.
7. **MIDI Transform:** non-destructive import, maqam fit, target-melody adaptation and instrument remapping.
8. **Studio UI:** Composer, Harmony Lab, MIDI Transform and Knowledge Library integrated with existing design tokens/icons.
9. **Verification and host delivery:** cross-platform tests, musical review, MIDI round-trip, FL Studio then other host verification.

**Release rule:** do not label the entire universal engine complete until all required instrument families and workflows have independent evidence. Release a clearly scoped first build containing only implemented and verified capabilities, while keeping the all-instrument target in the charter and roadmap.
