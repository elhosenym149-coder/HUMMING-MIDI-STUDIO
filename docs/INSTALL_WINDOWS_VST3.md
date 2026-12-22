# Install the HMS Voice-to-MIDI VST3 (Windows)

## Recommended: per-user installer

Download the latest successful Windows artifact named `hms-windows-installer` from the [HMS VST3 Build workflow](https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO/actions/workflows/vst3-build.yml). Extract the artifact ZIP and run `HMS-Voice-to-MIDI-Setup-x64.exe`.

The installer is intentionally **per-user and does not require Administrator elevation**. It installs the complete VST3 bundle to:

`%LOCALAPPDATA%\Programs\Common\VST3\hms_voice_to_midi.vst3`

Setup offers separate optional selections for FL Studio prototype integration files, a Cubase AI 16 setup guide, an Ableton Live Lite setup guide, and a Kontakt 8 compatibility guide. The Cubase/Ableton/Kontakt selections install documentation only; they do not claim completed host-specific adapters. The VST3 itself is installed once to the shared per-user VST3 folder.

If the optional FL Studio integration task is selected, its scripts, schemas, examples, and README are installed under the current user's Documents folder:

- `%USERPROFILE%\Documents\Image-Line\FL Studio\Settings\Hardware\HMS Bridge`
- `%USERPROFILE%\Documents\Image-Line\FL Studio\Settings\Piano roll scripts\HMS`
- `%USERPROFILE%\Documents\Image-Line\FL Studio\Settings\HMS Bridge`

Because the installer runs without elevation, Windows resolves `{userdocs}` and `{localappdata}` for the same user who launched setup. This avoids the prior elevated-installer risk of writing files into a different administrator profile.

## Manual installation (alternative)

The VST3 standard system-wide folder is:

`C:\Program Files\Common Files\VST3\`

You may copy the complete `hms_voice_to_midi.vst3` bundle there manually if you prefer a system-wide install. That manual operation requires Administrator permission. Do not copy only the inner DLL; preserve the entire bundle directory.

## FL Studio scan

1. Close and reopen FL Studio after installation.
2. Open **Options → Manage plugins**.
3. Ensure FL Studio scans the per-user VST3 location. If it does not discover the plugin automatically, add `%LOCALAPPDATA%\Programs\Common\VST3` to the plugin search paths if your FL Studio version exposes custom VST3 paths.
4. Run **Find installed plugins**.
5. Search for **HMS Voice to MIDI** / `hms_voice_to_midi`.

## MIDI routing is not yet host-verified

HMS is an audio-effect VST3 with mono audio input/pass-through and a VST3 event output. The FL Studio bridge currently provides read-only Channel Rack/Mixer inventory, and the Piano Roll script is append-only. Neither is a live project-control bridge.

For the first host test, route an audio source to the HMS effect, configure the wrapper's MIDI output if exposed by the installed FL Studio version, and verify note-on, note-off, and pitch-bend at a receiving instrument. Do not treat plugin discovery or a moving UI control as proof that MIDI reached the instrument.

## Verification boundary

- Windows and Linux CI build: passed for the previously published artifact.
- Installer script: this per-user path change is covered by static regression tests and will be compiled by Windows CI.
- Actual installation, plugin discovery, FL Studio MIDI routing, real humming accuracy, and end-to-end latency: not yet verified on a user's Windows/DAW installation.
