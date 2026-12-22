# HMS Full VST Product Blueprint

**Status:** Engineering contract and delivery plan; not a claim that all features are already implemented.
**Product:** HUMMING MIDI STUDIO (HMS), independent VST3 for Windows x64.
**Primary host validation order:** FL Studio, Cubase AI 16, Ableton Live Lite. Kontakt 8 is a destination instrument hosted by a DAW, not a container into which HMS is installed.

## Product definition

HMS is a performance-to-arrangement workstation inside a DAW. It must turn a human performance, recorded audio, or a drawn contour into editable musical material, while keeping the original performance and every automatic interpretation inspectable.

The product is not accepted as complete merely because the VST3 scans, opens, or displays controls. Completion requires the workflows and evidence in this contract.

## Main workspace

1. **Capture** — input meter, input source, monitor, record, stop, take list, waveform, loop/selection, input gain and noise gate.
2. **Interpret** — Auto / Humming / Singing / Instrument imitation / Percussion / Audio; confidence, phrase segmentation, candidate alternatives, raw-vs-interpreted comparison.
3. **Maqam** — auto-detect or lock maqam and tonic; tuning profile; ajnas and scale degrees; quarter-tone/cents display; Raw, Expressive, Strict and custom strength. Never erase the raw pitch.
4. **Instrument roles** — lead, bass, keys, guitar, strings, winds, Arabic instruments, percussion, chords and custom profile. Each role has its own range, articulation and polyphony rules.
5. **Arrange** — multi-lane timeline with named/color-coded tracks, instrument icons, mute/solo/arm, phrase blocks, tempo/meter, snap, duplicate, split, merge and undo.
6. **Piano roll** — editable notes, velocity, duration, quantize, transpose, scale highlighting, microtonal pitch lane and note audition where a sound source is available.
7. **Expression** — pitch, pitch-bend, vibrato, dynamics, expression, sustain, articulation and ornament lanes. Show the difference between detected, inferred and user-edited data.
8. **Export / route** — live MIDI only where the host supports the tested route; otherwise MIDI file export and a host-specific import/bridge workflow. Never advertise a route that was not verified.

## Analysis engine architecture

Use a canonical event representation independent of UI and DAW:

- timestamp in samples and musical ticks;
- continuous pitch in cents, confidence and voicing;
- onset, offset, transient and phrase-boundary evidence;
- velocity/intensity and dynamics;
- role, instrument hypothesis and confidence;
- articulation/ornament hypotheses with provenance;
- selected maqam, tonic, tuning variant and raw pitch;
- source take, engine version and user edits.

Separate engines:
- **Voice/humming monophonic tracker:** low-latency causal path and offline refinement path.
- **Singing phrase engine:** note segmentation, vibrato separation, portamento and breath/rest detection.
- **Instrument imitation engine:** contour plus attack/decay and technique cues; target profile constrains interpretation but cannot manufacture certainty.
- **Percussion engine:** transient/onset classification, repeated strokes, accents, subdivisions and fills.
- **Polyphonic audio engine:** chord/multiple-note inference; explicitly experimental until benchmarked.
- **Maqam interpreter:** scale/tuning hypotheses and cents-aware mapping; retain chromatic/ornamental candidates.
- **Instrument performer:** role-aware register, articulation, phrase and voicing reconstruction.
- **Arrangement engine:** optional accompaniment proposals kept separate from transcription.
- **Editor/export engine:** deterministic event-to-MIDI projection and round-trip tests.

Real-time audio callbacks must not block, allocate unpredictably, access disk, or run heavy inference. Use preallocated buffers and a worker queue; report latency and dropped/overloaded state.

## Maqam and microtonal contract

Represent pitch internally as continuous cents, not only MIDI semitones. Each maqam profile must record tonic, tuning reference, degree offsets, ajnas, sayr/cadence information where curated, and provenance/review status. Support user lock, automatic hypotheses, and hybrid mode. For every correction expose raw pitch, proposed pitch, cents delta and confidence. Output projection must document pitch-bend range and channel behavior; do not claim MPE unless implemented and tested.

## Multi-instrument arrangement

A user can add several instrument lanes, each with icon, color, role, target patch label, MIDI channel, range, articulation map and independent processing settings. A performed lead may create an optional bass/chord/rhythm proposal, but the UI must label generated accompaniment separately from detected performance. Destination selection is explicit. Existing DAW material is read-only context unless the user invokes a clearly previewed write action.

## DAW and library boundaries

- **FL Studio:** first host adapter. Validate actual input capture, event output/recording and Piano Roll append workflow. Current bridge/importer scaffolding is not equivalent to live routing.
- **Cubase AI 16:** validate VST3 scan, editor, audio input and the available MIDI routing/export path. Do not label an audio effect as a MIDI insert.
- **Ableton Live Lite:** validate VST3 scan, editor and supported MIDI route/export. Do not assume Max for Live or Suite-only features.
- **Kontakt 8:** HMS outputs MIDI to a DAW MIDI/instrument track hosting Kontakt. HMS does not install inside Kontakt and must not claim to parse protected NKI internals. Use user-visible patch/articulation metadata when available; otherwise allow manual maps.
- **Library inspector:** user-selected folders only; read supported public metadata, never bypass DRM or inspect unsupported proprietary internals. Manual correction always available.

## UI/UX quality bar

Dark studio surface, restrained warm accent for maqam identity, teal for live signal, consistent spacing and typography. Persistent top status (input, host, latency, engine state). Distinct Capture / Arrange / Edit views, responsive resizing, clear disabled/experimental states, accessible contrast, tooltips and undo. Icons must be real bundled assets or drawn vector controls, not emoji-only decoration. Every visible control must be connected to a working parameter/action or clearly marked as unavailable.

## Release gates

### Gate A — host/editor integrity
- VST3 factory and controller instantiate.
- Editor view is returned and opens in a real host.
- Every control-tag resolves to a real controller parameter.
- Resize, close/reopen, preset/state save/restore and multiple sample rates tested.
- No missing resource or blank editor.

### Gate B — transcription
- Synthetic and recorded test corpus covering voice, humming, guitar-like monophonic input and percussion.
- Measure pitch error in cents, note-on/off timing, false notes, missed notes and latency.
- Report results by input family; do not generalize mono results to polyphonic transcription.

### Gate C — maqam
- Unit tests for all registered maqam/tuning profiles.
- Quarter-tone and bend-range tests, raw-vs-corrected preservation, intentional chromatic note tests.

### Gate D — editing and arrangement
- Edit notes and expression lanes; undo/redo; save/restore; deterministic MIDI export.
- Multi-lane track identity and role mapping; accompaniment clearly separated from transcription.

### Gate E — DAW compatibility
- Real host test matrix with version, OS, route, screenshots/logs and known limitations.
- Installer verifies actual bundle/resource layout and offers host guides separately from implemented adapters.

### Gate F — release
- Windows x64 signed or clearly unsigned installer status, versioned changelog, clean install/upgrade/uninstall tests, artifact checksum, and downloadable build.
- A CI pass is necessary but not sufficient; real-host validation is mandatory.

## Current known baseline and blockers

The current codebase contains a VST3 audio-effect processor with a monophonic pitch-tracking path, MIDI event output, maqam/tonic and expression parameters, VSTGUI descriptor, instrument labels, FL Studio bridge/import scaffolding, and DAW setup guides. It does not yet provide the complete capture/arrangement/piano-roll experience, separate instrument/percussion/polyphonic engines, verified DAW track recognition/continuation, or host-tested universal routing. Some current UI selectors are metadata-only and must not be represented as active engines.

The immediate source-level issue addressed alongside this contract: VSTGUI control tags must match the controller parameter titles exactly. The editor descriptor is updated to use the actual parameter titles for input mode, target instrument, note stability, bend range, MIDI channel, velocity and gate threshold. This source change still requires Windows CI and real-host validation.

## Engineering sequence

1. Stabilize editor/controller binding and prove real host editor creation.
2. Build the full UI shell and connect every active control to processor state.
3. Refactor canonical event model and add offline capture/refine pipeline.
4. Add maqam/tuning registry and cents-aware MIDI projection.
5. Add separate percussion and instrument-imitation engines.
6. Add polyphonic/chord engine with benchmarked confidence.
7. Add multi-lane arrangement, piano roll and expression editing.
8. Implement and verify FL Studio adapter; then Cubase and Ableton host routes.
9. Add library-aware articulation mapping and Kontakt destination workflow.
10. Package, regression-test and publish a release only after the gates above pass.
