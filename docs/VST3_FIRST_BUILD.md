# HMS VST3 — First Native Build

**Status:** first implementation; CI and DAW verification are required before calling this a working release.

## Current vertical slice

- Native VST3 target built with the official Steinberg VST3 SDK (MIT-licensed SDK).
- One mono audio input bus for a microphone/voice signal.
- One 16-channel VST3 event output bus.
- Streaming monophonic YIN-family pitch tracking with a 2048-sample analysis frame with sample-rate-aware 1x/2x/4x input decimation and a 512-sample effective-rate hop.
- Note-on/note-off events with continuous pitch-bend events at each analysis hop.
- Pitch-bend range is currently ±2 semitones; this preserves quarter-tone offsets and glides in MIDI-capable hosts that honor outgoing pitch-bend events.
- No audio output is generated; this is an audio-to-MIDI effect.

## Build

The VST3 SDK is fetched at the pinned commit below during CMake configuration. Its submodules are fetched recursively.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DHMS_BUILD_VST3=ON
    cmake --build build --config Release --parallel

The plugin bundle is named hms_voice_to_midi.vst3. On Windows, inspect the generated bundle under the build tree and copy it to the user's VST3 directory only after the host test passes.

## Current limitations

- Monophonic voice input only.
- Fixed pitch range 80–800 Hz and configurable RMS gate threshold and fixed confidence threshold.
- One MIDI channel; no MPE or per-note channel allocation.
- VST3 controller exposes Maqam, Tonic, Raw / Expressive / Strict interpretation, gate threshold, and pitch-bend range as host automation parameters. A custom graphical editor and parameter persistence still need host verification.
- No measured end-to-end latency or human-humming accuracy claim.
- A successful compile does not prove that FL Studio discovers the plug-in or routes MIDI from it. That requires a host-level test.

## Dependency and licensing

The plugin uses the official Steinberg VST3 SDK, pinned by commit in CMake and distributed under its MIT license. The SDK is not vendored into the repository. The project code remains independent of JUCE.
