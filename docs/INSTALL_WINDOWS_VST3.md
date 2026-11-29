# Install the HMS Voice-to-MIDI VST3 (Windows)

## Download

Open the VST3 Build workflow, select the latest successful run for the `main` branch (or the current release candidate branch), then download the `hms-vst3-windows-latest` artifact:

https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/workflows/vst3-build.yml

GitHub may require you to sign in to download Actions artifacts. Artifacts expire after the workflow retention period, so always use the latest successful run. Download the ZIP and extract it. Locate the folder named:

`hms_voice_to_midi.vst3`

Do not copy only the inner DLL; VST3 is a bundle directory and must keep its internal structure.

## Install

Copy the complete `hms_voice_to_midi.vst3` folder to:

`C:\Program Files\Common Files\VST3\`

If Windows asks for administrator permission, approve the copy. Close and reopen your DAW after installation.

## FL Studio scan

1. Open **Options → Manage plugins**.
2. Confirm the VST3 search path includes `C:\Program Files\Common Files\VST3\`.
3. Run **Find installed plugins**.
4. Search for **HMS Voice to MIDI** / `hms_voice_to_midi`.

## Important: MIDI routing is not yet host-verified

The plugin is an audio-effect VST3 with a mono audio input/pass-through and a VST3 event output. Its binary passes the Steinberg VST3 Validator, but that does not prove FL Studio exposes the generated MIDI events to another instrument.

For a first test, load it on an audio mixer insert that receives a microphone/input signal and confirm it appears and receives audio. Then inspect the FL Studio wrapper's MIDI output/routing options and route its output to a receiving instrument if FL Studio exposes that event output. Do not treat a visible plugin or moving pitch display as proof that MIDI reached the instrument.

If FL Studio does not expose the VST3 event output, the next engineering task is to add and test a dedicated FL Studio-compatible routing path rather than claiming MIDI routing works.

## Current verified status

- Windows VST3 build: passed.
- Steinberg VST3 Validator: 47/47.
- Native tests: 6/6.
- FL Studio discovery and MIDI-to-instrument routing: not yet tested.
- Real microphone/humming accuracy and end-to-end latency: not yet measured.
