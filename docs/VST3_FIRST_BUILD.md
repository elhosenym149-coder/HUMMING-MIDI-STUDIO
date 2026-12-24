# HMS VST3 — First Native Build

**Status:** Windows and Ubuntu builds pass; Steinberg VST3 Validator 47/47 and native tests 6/6 pass. FL Studio routing and real humming remain unverified.

## Current vertical slice

- Native VST3 target built with the official Steinberg VST3 SDK (MIT-licensed SDK).
- One mono audio input bus for a microphone/voice signal and a mono pass-through output, so the voice remains audible while MIDI is generated.
- One 16-channel VST3 event output bus.
- Streaming monophonic YIN-family pitch tracking with a 2048-sample effective-rate analysis frame, sample-rate-aware 1x/2x/4x input decimation, and a 512-sample effective-rate hop.
- Note-on/note-off events with continuous pitch-bend events at each analysis hop, plus two-hop note-transition hysteresis to reduce retrigger chatter.
- Pitch-bend range is adjustable from 1–12 semitones; the plug-in sends MIDI RPN 0 so compatible receiving instruments can match the selected range. Continuous pitch-bend events preserve quarter-tone offsets and glides.
- No audio output is generated; this is an audio-to-MIDI effect.

## Build

The VST3 SDK is fetched at the pinned commit below during CMake configuration. Its submodules are fetched recursively.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DHMS_BUILD_VST3=ON
    cmake --build build --config Release --parallel

The plugin bundle is named hms_voice_to_midi.vst3. On Windows, inspect the generated bundle under the build tree and copy it to the user's VST3 directory only after the host test passes.

## Current limitations

- Monophonic voice input only.
- Fixed pitch range 80–800 Hz and configurable RMS gate threshold and fixed confidence threshold.
- One selectable MIDI channel (1–16); no MPE or per-note channel allocation. Output note velocity and note-transition stability (1–5 analysis hops) are adjustable. Active note-offs and pitch bends remain on the channel that started the note, even if the channel parameter changes mid-phrase.
- VST3 controller exposes Maqam, Tonic, Raw / Expressive / Strict interpretation, gate threshold, pitch-bend range, MIDI channel, note velocity, note stability, and MIDI bypass as host automation parameters. All automation points are consumed, but effective changes are currently applied block-wise rather than sample-accurately. The Windows VSTGUI editor, controller parameter persistence, and processor component-state persistence are implemented; DAW interaction still needs host verification.
- The processor reports its 2048-sample analysis frame plus one 512-sample stabilization hop to the host (about 53–58 ms at 44.1–192 kHz, and about 116 ms at 22.05 kHz). End-to-end live latency and human-humming accuracy have not been measured.
- The mono voice signal is passed through unchanged, including when MIDI Bypass is enabled; the native integration test verifies sample-for-sample pass-through while note and pitch-bend events are emitted.
- A successful compile and VST3 Validator run do not prove that FL Studio discovers the plug-in or routes MIDI from it. That still requires a host-level test.

## Dependency and licensing

The plugin uses the official Steinberg VST3 SDK, pinned by commit in CMake and distributed under its MIT license. The SDK is not vendored into the repository. The project code remains independent of JUCE.
