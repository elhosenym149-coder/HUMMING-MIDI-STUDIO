# HUMMING MIDI STUDIO — Project Charter

**Version:** 1.0  
**Status:** Foundational baseline — research and architecture stage

## Purpose and vision
HMS transforms human vocal gestures, especially humming, visual musical gestures, imported MIDI and musical briefs into structured, expressive, editable MIDI. It must preserve musical intent rather than merely quantize detected frequencies into equal-tempered notes. Its long-term product also includes a universal, instrument-profile-driven MIDI composition and transformation engine.

## Primary workflows
- Hum a melody and receive editable MIDI.
- Compose chords, an independent harmony/counter-line, bass and rhythm around a selected or detected melody.
- Regenerate controlled variations while keeping the selected maqam, tonic, melody and register locked.
- Transform existing MIDI to a selected maqam/tonic, target melody, register, style or instrument profile without destroying the source.
- Use live humming to control a virtual instrument through MIDI.
- Draw a pitch/time gesture and turn it into a phrase.
- Select maqam and tonic to guide interpretation.
- Export and refine results in FL Studio; support other DAWs later.

## Scope
### In scope
- Audio input, preprocessing, and analysis.
- Monophonic Voice-to-MIDI as the first practical transcription milestone.
- Later polyphonic and vocal-harmony research.
- Fundamental-frequency estimation and confidence.
- Onset, offset, duration, pitch trajectory, vibrato, pitch bend, and velocity estimation.
- Arabic maqam and microtonal interpretation, including tonic and quarter-tone-aware behavior.
- Strict, Expressive, and Raw interpretation policies.
- Live analysis and MIDI output with measured latency.
- Drawing-to-Music interpretation.
- Instrument-oriented expressive MIDI output.
- Local, provenance- and license-aware knowledge packs and free/user MIDI pattern libraries.
- Universal MIDI composition, variation and non-destructive transformation.
- Modular DAW integration, beginning with FL Studio.

### Not part of the initial foundation
- Claiming studio-grade separation or polyphonic transcription without evidence.
- Treating a pitch detector as a complete musical-understanding engine.
- Committing to third-party technology before technical and license review.
- Copying MAI implementation or making HMS a MAI fork.
- Promising latency before measurement on defined hardware and settings.

## Product principles
1. Musical intent over raw detection.
2. Separate signal processing, musical interpretation, event representation, and output.
3. Microtonal behavior is native to the internal model.
4. Evidence-led delivery and honest status labels.
5. Modular engines and documented contracts.
6. Reproducible inputs, configurations, confidence, and provenance.
7. Independent project identity and governance.

## High-level capabilities
- Voice Analysis: capture, cleanup, pitch and temporal feature extraction.
- Musical Interpretation: phrase segmentation, event inference, maqam-aware interpretation.
- Universal Musical Event Model (UMEM): notes, continuous pitch, timing, articulation, controls, confidence, and provenance.
- Live Engine: streaming analysis and event delivery.
- Drawing Engine: gestures to time/pitch/expression trajectories.
- MIDI and DAW I/O: standard MIDI export and host-aware integration.
- Instrument Performance Mapping: expressive instrument behavior independent of sound-library choice.
- Universal Composer & Transformer: role-specific multi-track generation, chord/harmony/bass/rhythm engines, seeded variations and MIDI adaptation driven by local reviewed knowledge.

## Delivery stages
0. Research, requirements, and architecture.
1. Offline monophonic Voice-to-MIDI.
2. Maqam and microtonal intelligence.
3. Live humming and low-latency MIDI.
4. Drawing-to-Music.
5. Polyphony and vocal harmony.
6. Instrument mapping and broader DAW integration.

## Governance and success
The project maintainer approves scope, architecture, dependency adoption, and releases. Changes must be assessed against the complete system, interfaces, data contracts, tests, and roadmap.

Success is measured by reproducible transcription quality, expressive fidelity, maqam/microtonal correctness, stable live behavior, useful drawing interpretation, editable MIDI, and verified DAW workflows—not by feature labels alone.


## Universal instrument scope and staged delivery (2026-12-25)

**Long-term product scope:** HMS is intended to support musical performance across the world's instrument traditions, not only the initial selector list. The scope includes acoustic, electric, electronic, sampled and synthesized instruments; solo and ensemble variants; regional, folk, classical, contemporary and experimental instruments; and future user-defined instruments. The taxonomy is extensible and must not be treated as a closed list.

Instrument families to cover include:
- Voice and vocal ensembles.
- Plucked strings (guitars, basses, oud, qanun, harp, zither, lute families and regional variants).
- Bowed strings (violin-family instruments, regional bowed instruments and ensembles).
- Keyboard and struck-pitch instruments (acoustic/electric piano, organ, celesta, harpsichord, mallet instruments and related traditions).
- Woodwinds, flutes, reed instruments and regional breath instruments.
- Brass and other lip-reed instruments.
- Membranophones, idiophones, hand percussion, drum sets, orchestral percussion and regional percussion.
- Electronic instruments, synthesizers, samplers, drum machines, controllers and hybrid instruments.
- Instrument families and variants not yet catalogued; the registry must permit new entries without code redesign.

**Instrument support is a capability ladder, not a checkbox.** Each instrument/profile must declare separately whether HMS supports detection, monophonic or polyphonic transcription, register/range, articulation/technique recognition, expression extraction, performance-to-MIDI mapping, arrangement generation and tested library/DAW playback. Unknown or unsupported dimensions remain explicit.

**First experimental release:** deliver only the capabilities and instrument paths implemented in the current VST3 slice and verified by its build/tests. The current live path is mono audio input to monophonic pitch tracking and MIDI note/pitch-bend output with maqam/tonic controls. Instrument selectors/profile templates are intent/UI scaffolding, not proof of instrument recognition or instrument-specific reconstruction. The current offline arrangement engine is an early role-based foundation; current take exporter exports the captured lead only. Do not advertise universal instrument support in the first release.

**Expansion policy:** after user testing of the first build, expand instrument families in measured phases using reviewed profiles, representative annotated recordings, technique-specific tests and real playback validation. Keep every family in the long-term requirements and roadmap while marking its implementation state honestly.
