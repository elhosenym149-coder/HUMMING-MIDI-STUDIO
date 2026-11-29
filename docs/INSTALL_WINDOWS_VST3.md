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

The plugin is an audio-effect VST3 with a mono audio input/pass-through and a VST3 event output. Image-Line's current manual documents that VST/AU plug-ins can expose generated notes by selecting a MIDI Output port in the plug-in Wrapper Settings; the port can then be recorded or matched to a receiving plug-in's MIDI Input port. This is a documented host path, but HMS still needs a real FL Studio session test.

For the first host test:
1. Add HMS as an effect on a Mixer insert and route a microphone/input source to that insert.
2. Open the HMS wrapper menu/settings and set its MIDI Output port (for example, 1).
3. If testing a receiving instrument, set that instrument's MIDI Input port to the same number. Alternatively, record the exposed MIDI output to a MIDI track.
4. Enable the correct audio input and speak/hum a sustained note; verify note-on, note-off and pitch-bend data arrive at the target.
5. Test a quarter-tone glide and confirm the receiving instrument is configured for the same pitch-bend range.

Official FL Studio instructions: https://www.image-line.com/fl-studio-learning-content/html/channelrack.htm (VST/AU MIDI output port) and https://www.image-line.com/fl-studio-learning-content/html/plugins/MIDI%20Out.htm (port matching). Do not treat a visible plug-in or moving UI control as proof that MIDI reached the instrument.

If FL Studio does not expose the event output despite the documented wrapper port setting, investigate the host-specific VST3 event-bus configuration before considering a different routing architecture.

## Current verified status

- Windows VST3 build: passed.
- Steinberg VST3 Validator: 47/47.
- Native tests: 6/6.
- FL Studio discovery and MIDI-to-instrument routing: not yet tested.
- Real microphone/humming accuracy and end-to-end latency: not yet measured.
