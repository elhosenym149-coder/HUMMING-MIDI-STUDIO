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
