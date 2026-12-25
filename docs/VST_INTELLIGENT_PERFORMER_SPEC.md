# HMS VST — Intelligent Instrument Performer Specification

**Document status:** Proposed product/build specification  
**Target repository:** `HUMMING-MIDI-STUDIO`  
**Implementation branch:** `feature/live-vst3-voice-to-midi`  
**Knowledge source:** `maqam-stream-ai` (selective, versioned reuse; no runtime coupling)  
**Product boundary:** HMS remains independent from MAQAM AI, MAQAM-MIDI-AI-VST3, and any DAW.

## 1. Product vision

HMS VST is an intelligent performance-to-MIDI instrument. It listens to a human performance (humming, singing, vocalized instrument imitation, beatboxing/percussive sounds, or a played instrument), infers the musical intent and intended instrument role, then produces editable, expressive MIDI that can be sent to a virtual instrument in a DAW in real time or captured as a MIDI clip.

It is not merely a pitch-to-note converter. Its job is to reconstruct the most plausible playable performance while preserving the source performance and exposing alternatives when interpretation is uncertain.

## 2. User workflow

1. Insert HMS on an audio input/track or open its supported standalone/host capture route.
2. Choose **Performance Input**:
   - Humming
   - Singing / vocal melody
   - Instrument imitation (voice imitates guitar, bass, keys, strings, etc.)
   - Percussive vocal / beatboxing
   - Recorded instrument/audio (experimental until validated)
   - Auto-detect (offers a confidence-ranked suggestion; never silently locks a low-confidence guess)
3. Choose **Interpretation Target**:
   - Auto-detect instrument/role
   - Lead melody
   - Guitar
   - Bass
   - Piano / keys
   - Strings / orchestral
   - Winds / brass
   - Oud / qanun / violin / ney and other curated instrument profiles
   - Drums / percussion
   - Chordal accompaniment
   - Custom role/profile
4. Choose tonal policy:
   - Detect maqam/key from performance
   - Lock user-selected maqam + tonic before recording
   - Hybrid: selected maqam is a prior, but out-of-maqam notes remain visible as expressive/intentional candidates
   - Chromatic / no maqam correction
5. Monitor the analysis and select one of several candidate interpretations when ambiguity exists.
6. Send live MIDI to a target instrument/track, record MIDI, or export a multi-track MIDI file.
7. Reopen the generated result as editable notes, curves, articulations, and track roles.

## 3. Core product modes

### 3.1 Live Performer
Incremental low-latency analysis and MIDI event streaming. It must expose measured latency and overload status. Live mode may use a simpler causal model than offline mode; it must not block the audio thread or allocate unpredictably in the real-time callback.

### 3.2 Capture and Refine
Records source audio and analysis features, then performs a higher-quality second pass. The user can compare candidate interpretations, edit notes/curves, and commit the selected MIDI.

### 3.3 Generate Accompaniment
From a sung/hummed lead or chordal vocal, infer or ask for the intended harmonic role and generate optional chords, bass, rhythm, pads, or counter-lines. Generated accompaniment is a proposal layer and must be separately enabled; it must never be confused with transcription of what the user actually performed.

### 3.4 Draw / Edit
Retain HMS's drawing-to-music direction: user-drawn pitch/time curves can be interpreted under the same maqam, articulation, instrument-role, and output contracts.

## 4. Instrument-aware reconstruction

The target instrument changes how the same source contour is interpreted. Instrument profiles are constraints and performance vocabularies, not merely sound labels.

Each profile should declare, where evidence exists:
- playable pitch range and preferred register;
- monophonic/polyphonic behavior;
- polyphony limits and chord vocabulary;
- note attack/release and articulation families;
- legato, staccato, sustain, tremolo, vibrato, bends, slides, hammer-ons/pull-offs, trills, turns, grace notes, glissandi and instrument-specific ornaments;
- breath/bow/pick/pluck or strike behavior;
- phrase and rest behavior;
- tuning and microtonal capability;
- role suitability (lead, bass, chordal, percussion, texture);
- confidence, provenance, review status, and profile version.

### Initial target families

| Family | Reconstruction focus | MIDI expression |
|---|---|---|
| Voice / lead | continuous pitch, syllable/onset boundaries, vibrato, portamento | notes + pitch bend/CC where supported |
| Guitar / plucked strings | pick attacks, repeated notes, slides, bends, hammer/pull, chord voicings | notes, bends, articulation metadata; channel strategy documented |
| Bass | low-register fundamental, note length, groove placement, slides, repeated-note articulation | monophonic notes, bends, velocity |
| Keys / piano | simultaneous notes/chords, onset grouping, sustain and release | polyphonic notes, sustain CC |
| Strings / winds | legato phrases, bow/breath phrasing, vibrato, dynamics, transitions | notes + expression/CC; articulation keys where library supports them |
| Drums / percussion | transient/onset detection, hit classification, repeated strokes, accents, subdivisions and fills | drum-note events on declared percussion mapping |
| Oud / qanun / ney / violin | source-reviewed regional techniques, maqam-aware pitch and ornaments | microtonal pitch strategy plus articulation metadata |

Do not claim full polyphonic transcription or complete instrument technique recognition until benchmarked. Profiles may be introduced as reviewed tiers (experimental, beta, production).

## 5. Maqam and pitch interpretation

- Preserve raw measured pitch trajectory independently from every corrected or quantized interpretation.
- Support auto maqam/tonic hypotheses with confidence and alternatives.
- Allow the user to lock maqam and tonic before performance.
- Provide an on-screen scale/keyboard lane showing in-scale notes, microtonal degrees, and detected deviations.
- Offer correction policies: Raw, Expressive, Strict, and User-defined strength.
- In locked mode, do not force every note onto the scale: show the raw pitch, proposed maqam pitch, deviation in cents, and allow intentional chromatic/ornamental notes.
- Preserve tuning variants, ajnas, sayr, ghammāz, cadences, and ornament identifiers as distinct sourced knowledge, not flattened into a generic 12-tone scale.
- Internal pitch representation remains cents/continuous pitch; MIDI pitch bend/MPE or another declared strategy is only an output projection.

## 6. Candidate interpretations and user control

For uncertain passages, show ranked candidates with:
- instrument/role hypothesis;
- note sequence and timing;
- maqam/tonic hypothesis;
- rhythmic interpretation;
- articulation/ornament hypothesis;
- confidence and reasons/uncertainty;
- preview audition where an available sound source exists.

User actions: accept, edit, reject, compare, pin a choice for the current phrase, or set a preference for the current session. Auto mode must not silently convert uncertainty into certainty.

## 7. DAW and sound-library awareness

HMS must separate **performance inference** from **instrument playback**. It outputs MIDI; the DAW or connected instrument library renders sound.

### Library discovery and mapping

Build a Library Inspector that can:
- scan user-selected folders and supported plugin/library metadata with explicit user permission;
- identify plugin/instrument name, preset/patch name, file/container format, bank/program, articulation/keyswitch metadata, playable range, number of layers/groups where metadata is available, and whether a patch is solo, ensemble, section, or multi;
- distinguish a single instrument patch from a group/ensemble patch when evidence is available;
- read supported formats/metadata without bypassing DRM, proprietary protection, or unsupported file formats;
- allow manual correction and user-defined tags when metadata is missing;
- maintain a local searchable library catalogue with source path, scan date, metadata confidence, and user privacy controls.

### DAW routing

- Do not assume that an audio-effect insert can route generated MIDI to a Piano Roll. Host routing differs by DAW and plugin type.
- Define host-specific adapters and verify each host with a test matrix.
- Preferred routes: a VST3 instrument/MIDI processor arrangement supported by the host, a companion MIDI output plugin/virtual MIDI port where supported, or explicit MIDI file export/import.
- FL Studio must have a documented, tested path to route/record HMS MIDI into a target instrument/Piano Roll. A successful plugin scan alone is not acceptance.
- Provide track/role labels and destination mapping so a multi-part result can be routed to the right library patch.

### Library-aware performance mapping

When the selected patch exposes articulation metadata, map detected techniques to keyswitches, articulation lanes, or supported MIDI CCs. If no metadata is available, use a generic MIDI expression map and label unsupported techniques instead of guessing keyswitch notes.


## 7.1 Existing DAW Arrangement Recognition and Continuation

HMS should be able to inspect the currently open DAW project through a host-supported integration and present an **Arrangement Recognition** action (recognition/scan icon). The user can scan the project, review what HMS could identify, then explicitly select an existing track, instrument instance, or musical role as the continuation target.

### User workflow
1. User builds or loads an arrangement containing several instrument tracks/instances in the DAW.
2. User presses **Recognize Arrangement** in HMS.
3. HMS requests project/track information through the supported DAW integration and builds a read-only inventory.
4. The inventory lists each detected track with its DAW track name, instrument/plugin or patch when exposed, role/instrument hypothesis, MIDI/audio status, range/articulation metadata when available, and recognition confidence.
5. User selects the exact existing track/instrument to continue (or selects several tracks as context and one destination).
6. HMS analyzes the musical context and generates/records new MIDI for that destination while preserving existing material unless the user explicitly chooses replacement.

### What recognition should inspect
- DAW track and channel names, routing, instrument/plugin identity, exposed preset/program metadata, MIDI channel, and existing MIDI/audio regions where the host API permits.
- Existing notes and timing: tempo, meter, key/maqam clues, register, phrase boundaries, rhythmic density, chord/bass patterns, and arrangement role.
- Library Inspector metadata already indexed by the user, to resolve a plugin patch to a known instrument profile and articulation map.
- User labels and manual corrections, which take precedence over uncertain automatic classification.

### Continuation behavior
- Continue the selected track's musical role, register, articulation vocabulary, rhythmic feel, and phrase context rather than creating a duplicate instrument by default.
- Respect project tempo, meter, loop/selection range, snap/grid, track mute/solo state where exposed, and the selected destination.
- Treat existing notes as context. Never overwrite, delete, move, or revoice existing regions without an explicit user command and a preview/undo path.
- If the user selects multiple tracks, use them as arrangement context (for example bass + chords + drums) while writing only to the explicitly selected destination track(s).
- Distinguish observed facts from hypotheses: show the actual DAW track/patch identity separately from HMS's inferred role or instrument family.
- If the DAW does not expose reliable project/track data, offer a manual track/patch selection or MIDI/audio export/import workflow; do not pretend to have scanned the project.

### Integration boundary and safety
- Use a documented host SDK, scripting API, or a small DAW-side companion/bridge. Do not rely on screen scraping or guessing plugin state as the primary integration.
- Start with one verified host adapter (FL Studio is the first target); keep the project-inspection contract host-neutral. A read-only FL Studio Channel Rack/Mixer inventory bridge and append-only Piano Roll importer are now scaffolded under `integrations/fl_studio/`; neither has yet been executed inside FL Studio.
- Project scanning is read-only by default. Writing MIDI requires a selected destination and user action.
- No silent project edits, no arbitrary filesystem scans, and no unsupported access to proprietary plugin/sample data.
- Cache only the minimum project metadata needed for the current session, with a clear refresh action.

**Acceptance gate:** in a real supported DAW project with multiple instrument channels, HMS must list the channels it can actually inspect, let the user choose one existing destination, and add a generated MIDI phrase to that destination without altering unrelated channels or existing notes. Record a screen/video test and project diff for the host adapter. The current FL Studio bridge exports observed Channel Rack/Mixer metadata; the Piano Roll importer is an offline append path, not live routing.


## 8. Canonical event model and Maqam Stream reuse

HMS owns its real-time audio analysis and canonical performance reconstruction. Reuse selected stable concepts from `maqam-stream-ai` through a versioned adapter, not by importing its entire runtime into the VST.

Reuse candidates:
- Musical intent/brief contract: tempo, meter, tonal center, maqam, style, sections, roles, and user overrides.
- Event semantics: integer timing ticks plus pitch in cents, velocity, role/track, articulation/ornament, source knowledge IDs, engine version, seed, and warnings.
- Maqam record schema/registry: tuning variants, ajnas membership, sayr, optional ghammāz, cadences, ornaments, provenance, confidence, review status.
- Rhythm record schema/registry: meter, subdivisions, ordered stroke positions, sound/accent, variants, provenance, confidence, review status.
- Validation philosophy: only reviewed/approved knowledge is production-eligible; preserve unknown/disputed fields and source provenance.
- Deterministic melody/rhythm/bass/harmony/arrangement engines may be called by an offline companion service or ported behind a clean C++ domain interface after contract tests.

Important limits from the source repository:
- Its architecture describes a proposed layered system; the initial implemented slice is deterministic symbolic MIDI generation, not live audio-to-instrument inference.
- The current melody layer is a generic contour grammar, not validated maqam sayr.
- The starter rhythm engine is a generic groove, not a complete validated iqa'at corpus.
- The maqam schema is structural and requires real sourced records and expert review.
- Knowledge import preserves source structure; it does not certify musical correctness.
Therefore HMS must not market these components as a complete expert corpus or pretend they already solve audio transcription.

Integration rules:
1. Pin a specific `maqam-stream-ai` commit/schema version in an integration manifest.
2. Import only the needed schemas/records via adapters; keep HMS build self-contained and license-compliant.
3. Preserve original IDs, provenance, review status, and unknown fields.
4. Add round-trip fixtures from actual imported records before production use.
5. Keep a fallback when a knowledge pack is absent or incompatible.
6. Never overwrite raw pitch/audio evidence with a knowledge-based interpretation.

## 9. High-level architecture

Audio / mic / host input
→ Input mode classifier
→ Signal conditioning and onset/transient analysis
→ Pitch/voicing/polyphony/rhythm feature extraction
→ Performance and instrument-role hypothesis engine
→ Maqam / tonic / scale constraint resolver
→ Instrument technique and articulation decoder
→ Candidate ranking + confidence/uncertainty
→ Canonical HMS event model (UMEM-compatible extension)
→ Live MIDI scheduler OR offline refinement
→ DAW/virtual MIDI adapter OR MIDI Type 1 export
→ optional generated accompaniment engine (clearly separated from transcription)

Cross-cutting: model registry, local knowledge packs, diagnostics, provenance, CPU/latency monitor, privacy controls, evaluation and host compatibility tests.

## 10. Build phases and gates

### Phase 0 — Contract and host feasibility (must precede feature expansion)
- Audit current VST3 processor/controller, MIDI event bus, UI resources, and Windows package contents.
- Confirm whether the chosen VST3 class/category and host route can deliver MIDI in FL Studio. If not, design a compatible companion/dual-plugin route before claiming live DAW output.
- Define UMEM extensions for source type, instrument hypotheses, polyphonic events, articulation, confidence, raw/interpreted pitch, and library mappings.
- Pin Maqam Stream schemas/commit and create adapter contract tests.
**Exit gate:** written host-routing proof plan, event schema, dependency/license inventory, and reproducible package manifest.

### Phase 1 — Reliable monophonic humming/singing
- Fix and validate custom VSTGUI editor and setup package.
- Support Humming vs Singing modes, raw/expressive/strict, locked or auto maqam/tonic, pitch lane, confidence, and multiple note candidates.
- Offline capture/refine and MIDI export.
**Exit gate:** annotated monophonic test corpus, measured note/pitch/onset metrics, working GUI on Windows, successful MIDI import into target DAW.

### Phase 2 — Instrument profiles and expressive lead
- Guitar, bass, keys, strings/winds profiles with range, articulation and technique vocabularies.
- Detect slides, bends, vibrato, repeated attacks, note boundaries and phrase structure as supported by evidence.
- Add profile-specific MIDI expression and editable articulation lane.
**Exit gate:** per-profile test fixtures and documented supported/unsupported techniques.

### Phase 3 — Percussion and rhythm
- Percussive input mode; transient/onset classification, hit categories, accents, subdivisions, tempo and meter hypotheses.
- Reviewed iqa'at/rhythm packs from Maqam Stream only where provenance/review status allows.
- Drum MIDI mapping and editable groove candidates.
**Exit gate:** annotated rhythm corpus, event F1/timing report, host playback verification.

### Phase 4 — Polyphony, chords and accompaniment
- Polyphonic pitch/onset analysis for chordal singing/keys.
- Separate detected source events from generated chord/bass/accompaniment proposals.
- Harmony engine uses reviewed knowledge and transparent constraints; ambiguous chord options are selectable.
**Exit gate:** polyphonic benchmark and clear transcription-vs-generation UI.

### Phase 5 — Library Inspector and DAW adapters
- Scan selected library metadata, classify solo/ensemble/section/multi patches, expose range and articulation metadata.
- Map techniques to keyswitch/CC/articulation lanes when known.
- FL Studio route first; then other DAWs by explicit adapter.
**Exit gate:** real-world library scan fixtures, manual override, and host-by-host MIDI recording tests.

### Phase 6 — Advanced live performer
- Optimize causal inference, buffering, latency, CPU and device recovery.
- Live candidate stability and user-selectable latency/quality profiles.
- Optional local ML models with model manifests, checksums, licenses and CPU benchmarks.
**Exit gate:** measured latency distributions, long-session stability, overload recovery and live DAW recording evidence.

## 11. UI design requirements

The main view should make the performance workflow obvious:
- Top mode selector: Humming / Singing / Instrument imitation / Percussion / Auto.
- Target selector: Auto, Guitar, Bass, Keys, Strings, Winds, Oud, Qanun, Violin, Ney, Drums, Chords, Custom.
- Maqam panel: Auto / Lock; maqam and tonic selectors; tuning/scale keyboard; correction strength.
- Live analysis panel: waveform or level, pitch curve, note lane, rhythm/onset lane, confidence and latency.
- Candidate panel: ranked alternatives and accept/compare actions.
- Output panel: Live MIDI, Capture MIDI, Export MIDI; destination/track/role; expression mode.
- Library panel: selected patch, solo/ensemble classification, range, articulations and mapping confidence.
- Advanced panel: buffer, CPU, pitch bend range/MPE strategy, MIDI channel, diagnostics.
UI must never imply an unavailable feature is active; experimental features are visibly marked.

## 12. Non-functional and safety constraints

- Audio callback must be real-time safe: no network access, file scanning, model loading, blocking locks, UI calls, or unbounded allocations.
- Heavy analysis, library scans and offline refinement run on worker threads.
- Local-first processing by default; no audio upload without explicit user action and clear disclosure.
- Every model/knowledge pack has version, source, license, checksum, and compatibility metadata.
- Never scan arbitrary folders without user selection and permission.
- No DRM circumvention or unsupported proprietary sample extraction.
- Report confidence honestly; do not call uncalibrated scores probabilities.
- Preserve original audio and raw pitch trajectory.
- Numeric accuracy/latency targets are set only after baseline measurement on declared hardware.

## 13. Acceptance criteria for a usable release

A release is not complete because it compiles or appears in a plugin list. It must demonstrate:
1. Correct branded UI opens in supported host(s).
2. Humming and singing modes produce editable MIDI with source provenance.
3. Locked maqam/tonic visibly constrains interpretation without deleting raw evidence.
4. Candidate alternatives can be compared and selected.
5. At least one instrument profile has benchmarked expressive reconstruction.
6. MIDI can be recorded into the target DAW by a documented, tested route.
7. Live mode has measured latency and stable event scheduling.
8. ZIP distribution contains the complete VST3 bundle and required resources; installer is an optional separate convenience package.
9. Offline export/import remains available if host live MIDI routing is unsupported.
10. Maqam Stream integration preserves source IDs, schema versions, provenance and review gates.

## 14. Explicit non-goals / do not assume

- Do not merge HMS with MAQAM AI or MAQAM-MIDI-AI-VST3.
- Do not assume all instrument techniques can be inferred from a voice recording.
- Do not claim polyphonic transcription before benchmarks.
- Do not treat every sound library as readable; support only documented metadata/formats.
- Do not treat MIDI as audio or promise HMS itself renders a library's sound.
- Do not infer solo/ensemble patch identity when metadata is absent.
- Do not force 12-TET on maqam or erase intentional chromatic notes.
- Do not claim FL Studio routing works until an end-to-end host test passes.

## 15. Immediate engineering tasks

1. Audit the current VST3 descriptor/category, audio/event buses and FL Studio compatibility; decide whether a MIDI-effect/instrument companion is required.
2. Validate VSTGUI resource loading and fix the editor mismatch/host UI issue.
3. Correct UI control-tag mismatches (the controller parameter IDs and UI control tags must be identical; currently the UI uses `PitchBendRange`, `GateThreshold`, `MidiChannel`, `MidiVelocity`, and `NoteStability` while the controller parameter names are `Pitch Bend Range`, `Gate Threshold`, `MIDI Channel`, `MIDI Velocity`, and `Note Stability`; confirm exact VSTGUI tag binding before release).
4. Inspect the actual generated Windows artifact and verify every file in the installed VST3 bundle.
5. Add a reproducible direct ZIP package of the complete `.vst3` bundle alongside the optional EXE installer.
6. Add tests for raw-vs-interpreted pitch, locked maqam, candidate ranking, articulation events, percussion events, and DAW routing.
7. Implement only the next vertical slice after Phase 0 exit evidence is recorded.

## 16. Decision log

- **Accepted product direction:** HMS is an intelligent performance-to-MIDI performer, not just a humming pitch detector.
- **Accepted interaction direction:** user can select performance mode, target instrument, auto or locked maqam/tonic, and choose among interpretation candidates.
- **Accepted output direction:** offline editable MIDI and live MIDI are both first-class product modes; host-specific routing must be proven.
- **Accepted knowledge direction:** selectively reuse validated Maqam Stream contracts and reviewed records through adapters; do not couple HMS runtime to that repository.
- **Proposed enhancement:** library-aware articulation/keyswitch mapping and solo/ensemble classification, gated by available metadata and user override.
- **Not yet accepted as implemented:** polyphonic transcription, drum recognition, all instrument profiles, library scanning, chord generation, and universal live DAW routing.


## 7.2 Instrument icon catalog and profile selection

The initial instrument selector and icon taxonomy are defined in [INSTRUMENT_ICON_CATALOG.md](INSTRUMENT_ICON_CATALOG.md). The selector covers voice; acoustic/electric/classical guitar; bass variants; piano/electric piano/organ/synth; bowed strings; woodwinds; brass; oud, qanun, ney/nay and regional plucked instruments; drum kit and hand percussion; chord accompaniment; and custom profiles.

Icons are visual navigation aids only. Each choice must resolve to a versioned profile with playable range, polyphony, tuning, articulation vocabulary, technique support status, MIDI expression strategy and optional library/keyswitch metadata. Auto selection returns ranked hypotheses with confidence and alternatives. A user-selected instrument is a prior, not permission to fabricate techniques unsupported by the input.

The selector implementation is a persisted VST parameter/UI scaffold. Its 44 initial entries are mirrored by the draft machine-readable registry at `config/instruments/instrument_profiles.json`, and CI now checks exact label/order parity and unique profile IDs. Performance Input and Target Instrument are intent labels only in this prototype: neither changes the active monophonic pitch-tracking path. The UI says so. Instrument-aware DSP, articulation inference and profile-specific MIDI generation remain explicit implementation gates. See [INSTRUMENT_ICON_CATALOG.md](INSTRUMENT_ICON_CATALOG.md) for taxonomy, recognition contract and delivery gates.


## 7.3 Multi-DAW and universal plug-in interoperability

HMS defines a host-neutral adapter contract and target matrix in docs/DAW_PLUGIN_INTEROPERABILITY.md. Targets include Ableton Live Lite, Cubase AI 16, FL Studio, Native Instruments Kontakt 8 / Kontakt-based libraries, and generic VST3 instruments.

**Important separation:** HMS is a VST3 plug-in and cannot, merely by being loaded in a DAW, enumerate or inspect every other plug-in instance in that DAW. A companion scanner or DAW-side adapter must obtain host inventory through a documented host interface, an authorized metadata scan, or an explicit user-provided profile. A host that exposes only MIDI ports does not thereby expose project tracks, preset names, or a plug-in's private state.

The generic plug-in layer will discover public VST3 bundle metadata and class descriptors from user-approved locations; consume host-reported plug-in/track/preset identity where available; normalize vendor, product, format, version, category, bus layout, exposed parameters, MIDI/event capabilities, and stable IDs where supplied; associate the plug-in with a versioned HMS instrument profile; and let the user create or correct a profile when metadata is missing.

VST2 and proprietary formats are treated as host-reported or user-profiled sources unless a supported, licensed metadata route exists. HMS will not load arbitrary plug-in binaries merely to inspect them, reverse engineer protected formats, or assume that a parameter list describes sample layers or articulation maps.

### Ableton Live Lite
Primary compatibility path: VST3 plug-in discovery plus MIDI track/instrument routing where the installed Live edition exposes the required path, and Standard MIDI File import/export as the dependable interchange path. Virtual MIDI ports may be offered as an optional live bridge after host/device testing.

Max for Live / Live Object Model is an optional enhanced adapter only when the user's installed Live edition and license include Max for Live. It is not a dependency for Live Lite. MIDI Remote scripts are control-surface integrations, not a general project-inspection API.

### Cubase AI 16
Primary compatibility path: MIDI tracks, configured MIDI inputs/outputs, VST instrument routing, and Standard MIDI File import/export. The Cubase AI 16 MIDI Remote API is intended for MIDI-controller surface scripts and parameter mappings; it is not a general project or arbitrary VST-preset introspection API.

A dedicated Cubase adapter may use a separately verified host-supported interface if one is available to the user's edition. Until then, HMS uses MIDI ports and explicit file interchange and labels project scanning as unavailable rather than simulating it.

### Native Instruments Kontakt 8 and Kontakt libraries
Kontakt is treated as a destination instrument hosted by the DAW. HMS can send expressive MIDI to a Kontakt instance using the DAW's normal MIDI routing. Kontakt's internal sample groups, zones, encrypted containers, and proprietary instrument state are not assumed to be externally readable.

A library-aware bridge may consume metadata intentionally exposed by the instrument/library author, a user-authored HMS instrument profile, a voluntary Kontakt Script Processor (KSP) companion script that publishes supported patch identity/articulation/keyswitch/CC/range data, or public/user-accessible library metadata where the format and license permit.

If a Kontakt instrument does not expose its articulations or keyswitch map, HMS uses a generic MIDI profile and asks for a manual mapping. It never guesses a keyswitch from a patch name. Kontakt Factory Library and third-party Kontakt libraries are supported as playback destinations; automatic deep parsing of every NKI/NKX/NICNT/NKC file is not promised.

### Generic VST and instrument compatibility
The goal is broad compatibility through standards and adapters, not a claim that every plug-in's internals can be read. The generic adapter distinguishes:
1. Discovered: plug-in identity and public metadata are available.
2. Host-observed: the DAW reports an instance, track, routing, program, or exposed parameter.
3. Profile-mapped: a user or reviewed HMS profile maps the plug-in to an instrument role and MIDI expression vocabulary.
4. Library-aware: articulation/keyswitch/range details are backed by explicit metadata.
5. Verified: a host test proves MIDI reaches the selected instance and the intended articulation behaves correctly.

Every UI field carries one of these provenance states. Missing information remains unknown; it is never silently filled with guesses.

**Acceptance gate:** for each host/version, scan or manually select a real project, identify a destination, send or import a known MIDI fixture, verify notes and pitch expression at the destination, and confirm existing project material remains unchanged. Save a test report and exact host/plugin versions.


## Universal instrument scope and phased support (2026-12-25)

The intended product scope is every musical instrument and instrument tradition worldwide, including acoustic, electric, electronic, sampled, synthesized, hybrid, regional, folk, historical, orchestral, contemporary, ensemble and user-defined instruments. The taxonomy must remain open-ended; the initial selector list is not exhaustive and must never impose a fixed maximum.

For each instrument, support is declared independently for identity recognition, monophonic/polyphonic transcription, range/tuning, articulation and ornament detection, expression extraction, MIDI mapping, arrangement behavior and named sound-library playback. Each capability requires family-specific test recordings and evidence. Unknown instruments must be handled through explicit uncertainty and optional user-authored profiles, not guessed identities.

The initial experimental VST release remains a limited monophonic live voice/pitch-to-MIDI slice. Instrument selection is currently a target/prior UI parameter and does not mean an instrument-specific recognition model exists. Universal instrument coverage is a later staged objective, not a claim about the first build.


## Universal MIDI Composer & Transformer extension (2026-12-25)

The full, normative feature contract is now maintained in [Universal MIDI Composer & Transformer Engine](UNIVERSAL_MIDI_COMPOSER_ENGINE_SPEC.md). This extends the existing Intelligent Performer; it does not replace humming, singing, instrument imitation, drawing or the current arrangement/MIDI path.

The added product workflows are:
- Compose chords/voicings and an independent harmony or counter-melody line around a detected, imported, drawn or manually edited melody.
- Generate bass, percussion, pads, arpeggios and instrument-role parts using profile-specific performance behavior.
- Lock maqam, tonic, melody, tempo/meter and register, then create seedable Regenerate/Variation candidates that change only unlocked dimensions.
- Transform an imported MIDI part to a selected maqam/tonic, target melody, register, style or instrument profile, with a before/after event diff and non-destructive source preservation.
- Index licensed free MIDI collections and user-selected MIDI folders by their musical contents, with hashes, provenance, license, review state and local search.

The existing `MultiInstrumentArrangementEngine`, instrument profiles, expressive event model, multi-track projector and MIDI writer are the implementation foundation to reuse. The source knowledge in `maqam-stream-ai` is imported through versioned, portable Knowledge Packs; HMS remains self-contained after import and does not require a live runtime dependency on the source repository. Only reviewed/eligible knowledge may drive production generation. Research-only or uncertain records remain explicitly labeled.

This extension is a target specification, not a claim that chord analysis, independent counter-line composition, full MIDI library ingestion, controlled variation or general MIDI transformation are already implemented.
