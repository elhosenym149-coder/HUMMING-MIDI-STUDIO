# HMS — Engineering Roadmap

**Overall state:** Stage 0 — Foundation and research. A stage is not complete until exit evidence is recorded.

## Stage 0 — Foundation & Research
- [x] Independent HMS repository established.
- [x] Charter, architecture, module map, data flow, decision log, research register, QA policy established.
- [x] Draft traceable product requirements documented.
- [x] UMEM v0 conceptual proposal documented.
- [x] Stage 0 exit gates and remaining evidence recorded.
- [x] Initial technology/license desk assessment documented (not dependency adoption).
- [x] Initial evaluation protocol and corpus governance documented (corpus not yet assembled).
- [x] UMEM v0.2 contract semantics proposed for review (not frozen).
- [x] Draft JSON Schema and illustrative UMEM example created for review (not frozen).
- [x] Add UMEM draft smoke tests and a dependency-free reference semantic validator with positive/negative cases (not a full JSON Schema validator).
- [x] Offline monophonic Voice-to-MIDI vertical-slice plan drafted.
- [ ] Inventory prototype artifacts with hashes and versions; original archive must be reacquired.
- [ ] Confirm measurable acceptance thresholds using a reviewed pilot corpus.
- [ ] Complete exact-version/transitive-license review for any selected dependencies/models.
- [x] Pass cross-platform C++17/CMake toolchain spike and CI workflow on Windows and Ubuntu.
- [x] Add deterministic synthetic WAV fixture generator and reproducibility test (human-vocal corpus still pending).
- [x] Add isolated experimental YIN baseline and controlled-signal tests (passed Windows/Ubuntu CI; not production-adopted).
- [x] Complete end-to-end WAV reader / YIN probe CI, continuous-pitch trajectory checks, and malformed-input rejection tests (Windows/Ubuntu).
- [x] Validate experimental gap-based note hypothesis segmentation on two-note, glide, vibrato, and silence fixtures (Windows/Ubuntu CI).
- [x] Validate experimental MIDI 1.0 projection, loss report, and parse-back tests on Windows/Ubuntu.
- [x] Inspect exact nlohmann/json v3.12.0 release, tag-specific MIT license, and release checksums as a non-adopted UMEM serialization candidate.
- [x] Add a dependency-free frame-level pitch/voicing evaluation harness with positive and negative unit tests.
- [ ] Run end-to-end frame-level metrics against generated synthetic annotations on Windows/Ubuntu.
- [x] Pass Windows and Ubuntu C++17/CMake/CTest and Python fixture-generator CI jobs.
- [x] Capture compiler identity/version and CMake version in CI logs.
- [ ] Review and freeze UMEM contract through explicit ADR and full schema/semantic tests, then authorize production implementation.

**Exit gate:** approved requirements, architecture, dependency shortlist, evaluation plan, prototype inventory, and frozen UMEM contract—or explicit approved deferrals with rationale and impact.

## Stage 1 — Offline Monophonic Voice-to-MIDI
- [ ] Audio import and controlled capture.
- [ ] Pitch estimates with confidence and voicing.
- [ ] Onset/offset and note-event inference.
- [ ] Initial UMEM implementation and MIDI export.
- [ ] Annotated test corpus and quantitative evaluation.
- [ ] Listening/editing review.

**Exit gate:** reproducible results on defined real and synthetic test sets; documented failure cases; MIDI verified in target DAW.

## Stage 2 — Maqam & Microtonal Intelligence
- [ ] Formal maqam/tonic/tuning representation.
- [ ] Quarter-tone and continuous-pitch handling.
- [ ] Strict / Expressive / Raw policies.
- [ ] Modulation and ambiguous-note handling.
- [ ] Microtonal MIDI strategy and compatibility tests.

## Stage 3 — Live Humming & MIDI
- [ ] Streaming input, bounded buffers, live analysis.
- [ ] Latency measurement on defined hardware/load.
- [ ] MIDI scheduling, recovery, long-run stability, overload tests.

## Stage 4 — Drawing-to-Music
- [ ] Coordinate/time mapping specification.
- [ ] Points, lines, curves, and gesture interpretation.
- [ ] Expression and maqam-aware mapping.
- [ ] Editable preview and export.

## Stage 5 — Polyphony & Vocal Harmony
- [ ] Multi-pitch/source-separation evaluation.
- [ ] Vocal harmony and voice assignment research.
- [ ] Confidence-aware event inference and benchmark.

## Stage 6 — Instrument Performance & DAW Expansion
- [ ] Instrument-specific articulation/expression mapping.
- [ ] FL Studio workflow verification.
- [ ] Additional DAW adapters where justified.
- [ ] Packaging, installation, compatibility matrix, release QA.

**Priority rule:** Do not begin broad production implementation before Stage 0 exit criteria are met. Isolated experiments are allowed if labeled experimental and kept out of the production baseline.


## Intelligent Performer VST expansion
- [x] Draft full product/build specification in `docs/VST_INTELLIGENT_PERFORMER_SPEC.md`.
- [ ] Phase 0: prove FL Studio MIDI routing and plugin category/host strategy.
- [x] Compile Windows installer and inspect distributable contents; change installer to non-elevated per-user VST3 and FL Studio paths with static regression coverage. (Actual Windows installation/DAW discovery remains unverified.)
- [x] Add independent installer selections for FL Studio prototype files and Cubase AI 16 / Ableton Live Lite / Kontakt 8 setup guides; guides explicitly distinguish VST3 hosting from unfinished host adapters.
- [ ] Phase 0: define UMEM extensions and versioned Maqam Stream adapter fixtures.
- [ ] Phase 1: ship reliable humming/singing capture, interpretation candidates, locked maqam, and editable MIDI.
- [ ] Arrangement Recognition: inspect supported DAW project tracks/instrument instances, expose confidence and metadata, and let the user select an existing destination.
- [x] Add FL Studio read-only Channel Rack/Mixer inventory bridge and append-only Piano Roll importer scaffold; static syntax/contract tests added. (Not yet run inside FL Studio; no live VST-to-DAW routing claim.)
- [x] Add best-effort Channel Rack destination keys from channel name, plugin, type and duplicate ordinal; explicitly mark them as non-host GUIDs and re-read the inventory before continuation.
- [x] Add regression tests that keep all 44 VST instrument selector labels aligned with the versioned profile registry.
- [ ] Arrangement Continuation: generate/record MIDI into the selected existing track while preserving existing regions and using other tracks as context.
- [x] Define first-pass instrument taxonomy and icon labels; add persisted Performance Input and Target Instrument VST parameters plus VSTGUI selectors. (UI scaffold only; profile-aware processing not implemented.)
- [ ] Verify selector save/restore and VSTGUI rendering on Windows and in FL Studio.
- [ ] Bind selector choices to versioned instrument profiles and benchmarked technique-aware reconstruction.
- [ ] Later phases: instrument profiles, percussion, polyphony/accompaniment, library inspection, and measured live performance.


## Multi-DAW and instrument-library expansion
- [x] Define host-neutral DAW / plug-in adapter boundaries and capability evidence states.
- [x] Record Ableton Live Lite, Cubase AI 16, Kontakt 8, and generic VST3 target paths and their limits.
- [ ] Implement and test Ableton Live Lite MIDI file / port interchange adapter.
- [ ] Implement and test Cubase AI 16 MIDI track / port interchange adapter.
- [x] Implement a read-only generic VST3 bundle metadata scanner for public moduleinfo.json manifests; local tests pass against the shipped HMS Windows VST3 bundle. (Not a plug-in binary loader or preset/library inspector.)
- [ ] Define and validate the user-authored HMS instrument-profile manifest.
- [ ] Implement optional Kontakt KSP metadata handshake for libraries that opt in.
- [ ] Build the desktop Library Inspector and destination picker against the shared adapter contract.
- [ ] Run host-specific tests in Ableton Live Lite and Cubase AI 16; do not mark compatibility complete based only on VST3 scanning.
- [ ] Verify Kontakt 8 playback and articulation mapping with at least one Factory Library patch and one third-party library, recording exact versions and evidence.


## Current delivery state and first user-test release (2026-12-25)

The older stage checklist above is retained as historical research planning, but it is no longer an accurate description of the current implementation stage. Use this section as the active delivery roadmap and preserve the distinction between code presence, CI verification and real-host verification.

### Release 0 — current limited VST3 test build
- [x] Live monophonic audio-input pitch tracking and VST3 MIDI event output exist in the current branch.
- [x] Maqam/tonic and interpretation controls exist in the VST3 parameter/UI layer.
- [x] Capture worker and take management foundation exist.
- [x] Lead-only SMF export worker and save/export bridge exist in code.
- [x] Early offline multi-instrument arrangement foundation includes explicit harmony segments, bass roots, chordal/arp roles and rhythm-pattern percussion.
- [x] Add cents offsets to explicit harmony tones and preserve static microtonal pitch through MIDI pitch-bend events; reject incompatible overlapping bends on one channel and reject microtones for profiles without pitch-bend support. This is a single-channel safety foundation, not MPE or full microtonal chord playback.\n- [x] Add tempo-derived Maqsum 4/4, Saidi 4/4, Malfuf 2/4, Wahda 4/4 and Straight Pop 4/4 groove presets with configurable percussion MIDI note maps; automated tests added. These are starter programmed grooves, not a complete humanized rhythm library.
- [x] FL Studio bridge scripts and host setup documentation exist as scaffolding.
- [ ] Finish Windows CI for the current head and inspect the exact artifact.
- [ ] Verify the packaged Windows VSTGUI editor descriptor and actual editor opening in a real host.
- [ ] Verify live MIDI reception as a keyboard-like input in FL Studio, Cubase AI 16 and Ableton Live Lite; record exact host/version/routing evidence.
- [ ] Verify take capture/export in a real host and inspect exported MIDI in a DAW.
- [ ] Publish a clearly labelled experimental build with known limitations and a test checklist.

**Release 0 does not include:** universal instrument recognition; all instrument-specific techniques; robust mixed/polyphonic transcription; drawing-to-Music; production-quality automatic arrangement; complete multi-track take export; automatic DAW track recognition/continuation; or proven live multi-lane output.

### Release 1 — stabilize core and expressive transcription
- Complete source/provenance-aware event model and raw-versus-interpreted pitch preservation.
- Improve humming/singing segmentation, onset/offset, vibrato, slides, ornaments and dynamics using annotated human recordings.
- Make preselected tempo, maqam and tonic first-class input constraints.
- Implement expressive quantization that preserves intentional timing and groove.
- Measure latency, CPU, memory, overload recovery and long-duration stability.

### Release 2 — multi-track arrangement and MIDI
- Infer or accept explicit harmony/chord progression and meter/rhythm patterns.\n- [x] Generate initial tempo-derived percussion groove presets (Maqsum, Saidi, Malfuf, Wahda and Straight Pop) independently of the lead melody.\n- [ ] Add swing/humanization, regional groove variations, percussion articulations and reviewed reference-performance comparisons.
- [ ] Design and implement a separate MPE/member-channel projection mode: explicit zone setup (RPN 6), per-member bend sensitivity (RPN 0,0), one-note channel ownership, note/bend routing, reset-before-reuse, deterministic exhaustion handling, and ambiguity rejection. Keep the existing single-channel projector as the compatibility path.
- Build independent style-aware bass, chord, piano/keys, guitar, pad, arpeggio, counter-melody and percussion generators.
- Add instrument-specific range, voicing, articulation and playable-technique constraints.
- [x] Add a core `encodeArrangement()` API that converts generated lanes to named SMF Type 1 tracks; regression test added.\n- [x] Add `PerformanceTakeMidiExportWorker::startArrangement()` so completed lanes are encoded and written on a background thread; worker regression test added.
- [ ] Connect a real arrangement planner to the worker and expose a separate VST UI action. The existing Take export remains Lead-only.
- [ ] Validate track identity, timing, expression and playback in a real DAW.
- [x] Configure MIDI 1.0 pitch-bend sensitivity with RPN 0,0 before bend-dependent notes; reject dynamic bend frames that would retune multiple active notes on one channel. This does not implement MPE.
- Keep accompaniment separate from the source/transcribed lead and expose editing/preview.

### Release 3 — universal instrument coverage
- Expand the global taxonomy beyond the initial 44 starter profiles; no fixed maximum.
- Add reviewed profile data for every instrument family and its regional/electronic variants.
- Build and benchmark audio-to-performance engines per instrument family and per supported technique.
- Add polyphonic transcription only where family-specific evaluation demonstrates acceptable performance.
- Add user-authored/custom profiles and versioned import/export.
- Maintain a capability matrix per profile: detect, transcribe, polyphony, techniques, expression, MIDI map, arrangement and playback.

### Release 4 — drawing, audio and advanced workflows
- Drawing-to-Music with editable gesture curves and maqam-aware interpretation.
- Offline audio import and analysis workflows with declared formats.
- Mixed-audio/source-separation research as a separate capability from isolated instrument transcription.
- Multi-lane capture/arrangement editing, undo/redo, provenance and non-destructive editing.

### Release 5 — DAW and library ecosystem
- Verify and maintain adapters for FL Studio, Cubase AI 16 and Ableton Live Lite.
- Add keyboard-like live MIDI routing, project/track inventory and safe selected-track continuation only where host APIs permit.
- Map supported VST3/AU/library metadata and Kontakt-visible patch/articulation data; do not claim access to protected NKI internals.
- Complete installer, update/uninstall, compatibility matrix and release QA only after product gates pass.

### Universal instrument coverage policy
"All instruments in the world" is the long-term product requirement. It is not a claim that an exhaustive finite list already exists or that all instruments can be recognized from arbitrary mixed audio. The taxonomy must remain extensible. Every profile and capability is evidence-gated; support for one instrument in a family does not automatically imply support for all family members.

### Roadmap status vocabulary
- **Implemented:** source code path exists.
- **CI-verified:** automated build/tests pass for the stated commit and platform.
- **Host-verified:** actual workflow tested in the named DAW/version.
- **Experimental:** limited prototype; behavior/accuracy not yet accepted.
- **Planned:** specified but not implemented.
- **Not supported:** explicitly outside the stated build.


## Stage 7 — Universal MIDI Composer, Knowledge Library & Transformer
- [ ] Audit and connect the existing `MultiInstrumentArrangementEngine`, instrument profiles, event model, multi-track projector and MIDI writer; do not duplicate these systems.
- [ ] Define and validate a versioned Knowledge Pack contract for reviewed maqam, rhythm, style, melody, harmony, bass, instrument and arrangement knowledge from `maqam-stream-ai`.
- [ ] Build local MIDI Knowledge Library ingestion for licensed free collections and user-selected folders; index MIDI contents, hashes, provenance and licenses without modifying originals.
- [ ] Implement maqam/tonic/melody/register hypotheses and explicit user locks.
- [ ] Implement chord candidates, voicing/inversion, voice-leading and a genuinely independent harmony/counter-line.
- [ ] Expand independent bass, percussion, pad, arpeggio and instrument-family role engines.
- [ ] Add seedable Regenerate/Variation, candidate history, A/B comparison and constraint locks.
- [ ] Add non-destructive MIDI Transform: maqam fit, target-melody adaptation, register/instrument remapping and optional role generation.
- [ ] Integrate Composer, Harmony Lab, MIDI Transform and Knowledge Library views using the shared icon and design system.
- [ ] Verify MIDI round-trip, musical constraints, source preservation, cross-platform CI and real FL Studio workflow.

**Stage 7 exit gate:** approved knowledge-pack/license manifest; repeatable local indexing; musical review of chord and counter-line outputs; deterministic variation with locked-constraint tests; non-destructive MIDI transformation; editable multi-track MIDI verified in the first supported DAW. Universal instrument coverage remains staged by family and is never inferred from a generic engine test.
