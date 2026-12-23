# HMS Pre-Record Setup and Performance Workflow

**Status:** Accepted product requirement, implementation in progress. This document defines the user workflow; it does not claim every capture or DAW-routing feature is already implemented.

## 1. Session setup comes before Record

The first screen must be a preflight/session setup stage. The user can set or inherit:

- Tempo (BPM): manual value or host tempo when the host exposes a reliable musical transport/tempo connection.
- Meter and count-in.
- Maqam and tonic, with optional automatic detection; lock the selected values before capture when desired.
- Input mode: humming, singing, one pitched instrument, percussion/beatboxing, or recorded audio.
- Tuning/correction profile and correction strength.
- Quantize grid, swing, strength, and timing tolerance.
- Destination mode: one solo instrument, multiple separately routed instruments, or a selected multi-instrument library/set.

A setup choice must be saved with the take and included in the exported project metadata where practical.

## 2. Tempo, maqam, and pitch correction

Maqam/tonic correction is cents-aware and must preserve the untouched source contour. Every correction decision retains raw pitch, corrected pitch, cents delta, confidence, and the selected maqam/tonic. Raw, Expressive, Strict, and user-adjustable strength are distinct modes.

Tempo is not inferred from vocal pitch. It comes from the user or a verified host transport/tempo feed. A tempo change during a take must be represented as a tempo map or explicitly flagged as unsupported; do not silently flatten a changing host tempo into one BPM value.

## 3. Human-feel quantization

The default for expressive/solo performance is **soft quantization**, not destructive hard snapping:

- Detect note onsets and phrase boundaries.
- Offer musical grids (1/4, 1/8, 1/16, triplets and user subdivisions).
- Move onsets toward the nearest grid line by a user-controlled strength.
- Preserve small intentional timing deviations and articulation; do not quantize every note to an identical rigid start.
- Keep note duration, legato overlap, swing/groove, grace notes, ornaments and expressive timing as separate editable data.
- Show original and adjusted timing and allow bypass/undo.
- Hard quantize is an explicit optional mode, never the default.

The algorithm must avoid snapping notes across phrase boundaries or collapsing repeated fast notes onto one grid position. It should use a tolerance window and confidence-aware onset selection.

## 4. Microphone and DAW capture modes

Two distinct capture routes are required:

1. **HMS direct microphone:** user selects an input device in HMS, monitors level, sets gain/noise gate, and records directly into an internal take buffer. Device enumeration, permissions, sample-rate negotiation and monitoring must be handled by a dedicated capture subsystem. Disk writing and heavy analysis stay off the real-time callback.
2. **DAW microphone/audio track:** user creates or selects an audio track in the DAW, chooses the microphone/interface input there, and routes that track's audio to HMS. HMS analyzes the audio input and emits MIDI events only through a host route that has been verified for that DAW/plugin role.

The UI must clearly identify which route is active. Never promise that a VST3 can enumerate/select the system microphone if the host owns audio-device routing. Never label an audio-effect plug-in as a MIDI insert. If a DAW cannot record the plug-in's MIDI event output from the chosen track type, provide a tested alternative: a MIDI file export or a host-specific bridge/import workflow.

## 5. Destination and performance layout

Before recording, the user chooses one of:

- **Solo:** one instrument profile and one MIDI lane.
- **Multi-instrument:** several explicitly selected instrument lanes, each with independent role, range, channel, articulation map, mute/solo/arm and destination.
- **Multi-instrument library/set:** a named library or user-created set with known patch metadata. HMS may use documented/user-visible metadata and manually supplied maps; it must not claim to inspect protected NKI internals or infer undocumented Kontakt keyswitches.

A single performed line can be assigned to one instrument or used as source material for an explicitly labeled arrangement proposal. Generated accompaniment must remain distinguishable from directly detected performance. True simultaneous polyphonic transcription is a separate engine and must not be implied by selecting multiple destination instruments.

## 6. Recording lifecycle

Preflight -> input check -> count-in -> record -> stop -> refine -> review raw/corrected timing and pitch -> assign/edit lanes -> export/route.

The user can choose whether the take follows the DAW transport or HMS's own record/stop controls. Host sync is available only where tested. The original take is never overwritten by correction or quantization.

## 7. Validation gates

- Test direct microphone capture on supported Windows devices and sample rates.
- Test DAW-fed audio and MIDI recording separately in FL Studio, Cubase AI 16 and Ableton Live Lite.
- Verify tempo inheritance and tempo-map changes.
- Measure soft-quantize timing error and ensure small intentional deviations remain.
- Test one-lane, multi-lane and Kontakt-hosted library workflows independently.
- Clearly label experimental polyphonic, timbre-recognition and library-specific articulation capabilities.


## Implemented quantize subdivisions

The worker-side soft quantizer and pre-record configuration validator accept straight grids (quarter, eighth, sixteenth and 32nd) plus triplet grids (eighth-note triplets and sixteenth-note triplets). The triplet subdivisions are encoded as denominators 12 and 24 respectively, using one quarter-note duration divided into that many equal subdivisions per four quarter-note beats. Native tests cover both session validation and actual quantizer output. This is algorithm/configuration support only; a pre-record UI and capture-lifecycle hookup remain outstanding.

The quantizer regression suite also checks that swing delays odd subdivision slots (rather than applying a straight-grid snap), while preserving the non-destructive source take. The swing regression is included in the current CI run; it is not counted as passing until that run completes.


## Implemented worker-side session lifecycle

A core pre-record session engine now provides the worker-side lifecycle: validate and snapshot the selected session configuration, prepare a named take with its sample rate and capture-source metadata, start at a sample position, append validated performance events, and finish by preserving a normalized raw take plus a separate soft-quantized take and summary. Cancel returns the session to its ready state. Native tests cover lifecycle transitions, start-position rejection, metadata, non-destructive refinement, and cancellation.

This is a core lifecycle component, not yet the finished pre-record screen or a live capture hookup. It is not real-time safe and must be called by a capture/analysis worker, not from the VST3 audio callback. Host-tempo acquisition, count-in, audio buffering/worker handoff, direct-microphone device selection, DAW transport integration, and actual VST3 parameter/UI wiring remain outstanding.


## Audio-thread to capture-worker queue

Added a fixed-capacity, single-producer/single-consumer queue for transferring validated performance events from the VST3 audio thread to a capture worker. It uses a 4096-entry power-of-two ring, acquire/release index publication, no dynamic allocation, and no blocking waits in push/pop. Queue overflow is counted and the producer rejects the new event; it does not silently overwrite unread events. The native test covers invalid input, full-capacity behavior, FIFO ordering, reset while quiescent, and a 200,000-event producer/consumer stress pass.

The queue is currently a tested core primitive. The VST3 processor is not yet wired to publish its detected note/pitch events into it, and no capture worker currently drains it into PreRecordSessionEngine. Those integration steps remain separate so the real-time boundary and overflow policy can be tested before enabling recording controls.


## Native test assertion policy

The CMake test targets explicitly undefine NDEBUG in Release builds (`/UNDEBUG` on MSVC and `-UNDEBUG` on GCC/Clang). This keeps the repository's assert-based native checks active in CI instead of allowing Release optimization flags to compile the assertions away. The queue test uses a negative sample position as its invalid-event fixture, because a default-constructed PerformanceEvent is a valid zero-valued event.


With assertions enabled in Release CI, the note-segmenter test exposed an invalid fixture that attempted to flush a second note after only one pitch sample (zero duration). The fixture now supplies a second same-pitch hop before flush so the note meets its configured 500-sample minimum; the segmenter threshold itself is unchanged.


## Capture worker foundation

A dedicated worker now owns the pre-record session engine and drains the SPSC queue away from the audio callback. The audio-thread-facing enqueue path only validates and copies a fixed-size event into the bounded queue; session vector growth, quantization, and take construction happen on the worker. Start and stop are control-thread operations. Stop closes the producer gate, waits for in-flight producers off the audio thread, drains remaining events, and returns raw/refined takes plus the queue-overflow count. A completed worker can be restarted after its thread has joined.

Native coverage exercises invalid sample-rate rejection, worker state transitions, FIFO capture, retained maqam/tonic/tempo settings, empty-take finalization, and a second recording lifecycle. This worker is not yet connected to HmsProcessor's pitch-estimation callbacks or VSTGUI record controls; live VST recording is therefore still not claimed.
