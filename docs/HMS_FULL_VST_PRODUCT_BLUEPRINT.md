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
- **Windows Virtual MIDI keyboard route:** optional plug-in output to a separately created Windows virtual MIDI endpoint. The DAW selects that endpoint as an ordinary MIDI input; the route is independent of host VST3 event output. Do not enable both routes to the same track or duplicate notes may result.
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

The current codebase contains a VST3 audio-effect processor with monophonic pitch tracking, MIDI event output, maqam/tonic parameters, target-instrument profiles, input-mode-dependent pitch ranges, and an experimental onset-based percussion path. It still does not provide the complete capture/arrangement/piano-roll experience, robust polyphonic or timbre-aware instrument recognition, verified DAW track recognition/continuation, or host-tested universal routing. The multi-instrument arrangement engine remains offline and is not wired to live multi-lane output.

The immediate source-level issue addressed alongside this contract: VSTGUI control tags must match the controller parameter titles exactly. The editor descriptor is updated to use the actual parameter titles for input mode, target instrument, note stability, bend range, MIDI channel, velocity and gate threshold. This source change still requires Windows CI and real-host validation.

## Implementation status — 2026-12-23

The live processor now consumes the target-instrument and performance-input parameters. The target menu maps to 42 immutable-at-runtime generic MIDI profiles with conservative note ranges and pitch-bend/expression capabilities. These profiles constrain MIDI output; they do not load destination sounds or infer Kontakt library-specific keyswitches.

Input-mode behavior currently implemented:
- Auto: default 80–800 Hz analysis range.
- Humming: 70–650 Hz.
- Singing: 65–1100 Hz.
- Instrument imitation and recorded pitched source: 50–1500 Hz. This widens monophonic pitch tracking; it is not polyphonic or timbre recognition.
- Beatboxing/percussion: an allocation-free onset detector estimates broad low/mid/high energy and emits experimental GM kick (36), snare (38), and closed hi-hat (42) notes. It is not yet a trained drum/timbre classifier and must be validated against real beatboxing and percussion recordings.

Processor state is version 4 and reads prior processor-state versions 1, 2 and 3. Pitch-bend frequency calculation accounts for profile octave transposition. The percussion detector and expanded pitch-range tests are included in the native test suite.

CI evidence on the current implementation: Linux VST3 build, native tests (15/15), VSTGUI descriptor validation, and offline pitch-pipeline checks passed. C++17 CMake tests also passed on Linux and Windows. The Windows VST3 configure/build and all real-host DAW checks remain release blockers. CI does not prove that the editor opens or MIDI routing works in Cubase AI 16, FL Studio, or Ableton Live Lite.

The existing multi-instrument arrangement engine remains an offline engine requiring explicit source notes and harmony intervals. It is not yet connected to a live multi-lane VST output or a host track-recognition workflow.

The VST3 MIDI event path now establishes channel pitch-bend before the corresponding NoteOn, both for the first detected note and for note transitions. This avoids a brief equal-tempered attack before a quarter-tone/maqam bend is applied. A processor integration assertion checks that the first NoteOn is immediately preceded by the pitch-bend event at the same sample offset. This change is committed, but its new Windows/Linux CI run is still pending; it is not yet counted as a passed release gate.
VST parameter automation is now consumed at its sample offsets while iterating the audio block. Parameter point cursors use a fixed 128-entry stack/member capacity; the callback does not allocate a dynamic queue. Mode, channel, target-profile, bypass and pitch-bend-range transitions close/reset active state at the automation sample and re-issue channel-scoped bend-range RPN where required. A dedicated automated timing regression test is still needed; CI compilation and native integration results are pending.

## Engineering sequence

1. Stabilize editor/controller binding and prove real host editor creation.
2. Build the full UI shell and connect every active control to processor state.
3. Refactor canonical event model and add offline capture/refine pipeline.
4. Add maqam/tuning registry and cents-aware MIDI projection.
5. Validate and improve the experimental percussion engine; add timbre-aware instrument-imitation analysis beyond the current monophonic pitch-range mode.
6. Add polyphonic/chord engine with benchmarked confidence.
7. Add multi-lane arrangement, piano roll and expression editing.
8. Implement and verify FL Studio adapter; then Cubase and Ableton host routes.
9. Add library-aware articulation mapping and Kontakt destination workflow.
10. Package, regression-test and publish a release only after the gates above pass.


## Pre-record setup and capture workflow — 2026-12-23

The accepted pre-record workflow is specified in [HMS_PRE_RECORD_SETUP_AND_CAPTURE.md](HMS_PRE_RECORD_SETUP_AND_CAPTURE.md). Before recording, the user must be able to choose tempo, meter/count-in, maqam/tonic, input mode, correction strength, quantize grid/swing/tolerance, and destination mode (solo instrument, multiple instrument lanes, or a metadata-backed multi-instrument library/set).

The capture design has two explicit routes: (1) a future HMS standalone/direct-device capture subsystem, and (2) DAW-owned microphone/audio routing into HMS's audio input. A VST3 instance does not independently own the DAW's audio-device selection. MIDI event output is advertised only for a host route verified in that host; otherwise the fallback is a MIDI file or a tested bridge/import workflow.

Core worker-side components now added:
- `StandardMidiFileWriter`: Type-1 SMF byte encoder with a tempo track, independent named instrument tracks, delta-time encoding, note/CC/pitch-bend events and per-track pitch-bend RPN setup. It returns bytes; file-dialog integration and DAW round-trip tests remain outstanding.
- `PerformanceQuantizer`: non-destructive soft onset quantization with tempo/grid/swing/strength/tolerance controls, grace-note protection and expression-event alignment. It is a worker-side engine and is not yet connected to a capture UI or the live VST callback.

These additions do not imply completed direct microphone capture, host transport synchronization, real-time quantized MIDI, multi-lane VST output, or verified recording in FL Studio, Cubase AI 16 or Ableton Live Lite.

- `PreRecordSessionConfig`: validated session model for BPM/host-tempo preference, meter/count-in, maqam/tonic, correction mode, capture source, performance source, solo/multi-instrument/library-set destination and synchronized quantizer settings. It is configuration data only; the full pre-record UI, direct microphone device capture and host-tempo connection are still pending.


## Implementation status — Virtual MIDI keyboard bridge (2026-12-23)

The VST3 now has an optional **Virtual MIDI Keyboard** control (off by default). When enabled, the processor forwards its detected Note On/Off, Pitch Bend, and pitch-bend-range RPN/CC messages to a fixed-capacity single-producer/single-consumer queue. A dedicated worker thread performs Windows MIDI endpoint enumeration/open/send through WinMM. The audio callback only writes fixed-size events into the queue; it does not open devices, access disk, allocate, lock, or wait for MIDI I/O.

The default endpoint name is **HMS Virtual MIDI**. A Windows virtual MIDI endpoint provider (for example, loopMIDI) must be installed and a port with that exact name created first. HMS opens an existing endpoint; it does not install a driver or create a system port automatically. In the DAW, select the same port as a MIDI input on the instrument track and arm/record it. Use either the host's VST3 MIDI event route or the virtual-port route for a given track, not both.

Processor state is version 4 and retains compatibility with versions 1–3. The transport supports Note On/Off, Pitch Bend, and Control Change; the bridge is optional and independent of the existing host event output.

**Not yet verified:** real-world recording/routing in FL Studio, Cubase AI 16, and Ableton Live Lite; endpoint connection status in the UI; automatic port creation; standalone microphone capture; timestamp-aware offline take playback. The virtual-port worker is a live event transport, not a sample-accurate replacement for the host's internal event queue. A successful CI build is necessary but does not replace the DAW host test matrix.


## CI artifact inspection — 2026-12-23

Workflow run [51401429451](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/runs/51401429451) completed successfully on both Windows and Ubuntu. Both jobs passed native tests, VSTGUI descriptor validation and offline pitch-pipeline tests. The Windows job also passed validation of the packaged VSTGUI descriptor. Installer build and installer upload were intentionally skipped.

The Windows artifact ZIP was downloaded and inspected. It contains:
- `Release/hms_voice_to_midi.vst3/Contents/x86_64-win/hms_voice_to_midi.vst3` — Windows x64 plug-in binary.
- `Release/hms_voice_to_midi.vst3/Contents/Resources/hms.uidesc` — packaged VSTGUI editor description.
- `Release/hms_voice_to_midi.vst3/Contents/Resources/moduleinfo.json` — VST3 module metadata.
- `Release/hms_voice_to_midi.vst3/PlugIn.ico` — plug-in icon.

The packaged editor descriptor uses built-in Arial font declarations and has no external bitmap/font file references, so the inspected bundle has no missing separately referenced UI assets. This verifies bundle contents and descriptor packaging only. It does **not** prove that Cubase AI 16, FL Studio or Ableton Live Lite instantiate the plug-in editor successfully, nor that live MIDI recording works in those hosts. Those remain mandatory hands-on release gates.


## Virtual MIDI overload safety — 2026-12-23

The bounded Virtual MIDI SPSC queue now raises an atomic panic-recovery request when it overflows. The worker responds by sending All Notes Off on all 16 MIDI channels (when the endpoint is open), discarding stale queued events, and then resuming transport. This specifically protects against a dropped Note Off leaving a sustained note hanging in a destination instrument. The dropped-event counter remains available internally for future UI reporting.

This is a fail-safe recovery path, not a guarantee of lossless MIDI under overload. It still needs a stress test with a deliberately stalled/slow endpoint and a real DAW instrument. The change is under CI validation; it is not yet a passed release gate.


## Worldwide instrument coverage contract (2026-12-25)

HMS is intended to become a universal performance-to-MIDI and arrangement environment for **all musical instruments worldwide**, not a fixed Western instrument list. Coverage includes every instrument family, regional/traditional variants, historical and contemporary instruments, acoustic/electric/electronic/sampled/synthesized/hybrid instruments, ensembles and user-defined instruments. The registry is open-ended; the initial 44 selector entries are only a starter set.

The system must not treat "instrument support" as one binary property. For each instrument/profile, record independent evidence states for:
- identifying the instrument or family from an isolated performance;
- transcribing monophonic or polyphonic notes;
- pitch range, tuning, transposition and playable constraints;
- attack, sustain, release, dynamics and continuous pitch;
- instrument-specific articulation, ornaments and techniques;
- MIDI expression/keyswitch/controller mapping;
- arrangement generation and role-specific musical behavior;
- playback compatibility with a named plugin, patch or sound library.

A profile may be supported for one capability and unsupported for another. A detected family must not be treated as proof of exact instrument identity. Isolated-instrument transcription must not be treated as mixed-audio source separation. Every inferred technique must carry confidence/provenance, and the engine must not invent details absent from the recording.

**First user-test release remains limited:** the current live engine is monophonic pitch tracking with maqam/tonic controls and MIDI note/pitch-bend output. The instrument selectors are not instrument recognizers. The current take exporter is lead-only, and the arrangement engine is an offline early foundation rather than a complete universal arranger. Universal coverage is a roadmap target and must be built family by family with annotated data, explicit capability states, tests and playback verification.


## Universal MIDI Composer & Transformer

The full feature contract is specified in [UNIVERSAL_MIDI_COMPOSER_ENGINE_SPEC.md](UNIVERSAL_MIDI_COMPOSER_ENGINE_SPEC.md). HMS is not only a performance-to-MIDI converter: it must also compose new multi-role MIDI and transform existing MIDI non-destructively.

### Composer
- Accept humming/singing, instrument performance, drawn or edited phrases, imported MIDI, and a blank musical brief.
- Detect or let the user lock maqam/tonic/tuning, melody, register, tempo/meter, style and target instrument.
- Generate chord progressions and instrument-playable voicings, an independent harmony/counter-line, bass, percussion, pads and other supported roles.
- Keep source transcription, generated proposals and user edits distinct.

### Regenerate and variation
- Provide a seedable variation action with candidate history and A/B comparison.
- Keep user-locked maqam, tonic, melody, register, tempo/meter, chords and selected notes unchanged.
- Vary only unlocked voicing, inversion, bass motion, counter-line, groove, articulation, ornaments and texture.

### MIDI Transform
- Import and analyze existing MIDI, then adapt it to a selected maqam/tonic, target melody, register, style or instrument profile.
- Show a before/after event diff, report conflicts, preserve the original source and apply results to a new take by default.
- Preserve tempo/rhythm or pitch/contour independently according to explicit user choices.

### Knowledge and library
- Use versioned local Knowledge Packs derived selectively from `maqam-stream-ai`.
- Index licensed free MIDI collections and user-selected MIDI folders by musical content, not filename.
- Preserve source/license/provenance and quarantine unclear-rights material.
- After pack import, the local engine must work offline; no mandatory runtime dependency on the source repository.

The existing HMS arrangement engine, event model, instrument profiles, multi-track projector and MIDI writer are the starting implementation to extend. This specification does not claim that all these workflows are implemented today.
