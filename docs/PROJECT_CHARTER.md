# HUMMING MIDI STUDIO — Project Charter

**Version:** 1.0  
**Status:** Foundational baseline — research and architecture stage

## Purpose and vision
HMS transforms human vocal gestures, especially humming, and visual musical gestures into structured, expressive, editable MIDI. It must preserve musical intent rather than merely quantize detected frequencies into equal-tempered notes.

## Primary workflows
- Hum a melody and receive editable MIDI.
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
