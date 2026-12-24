# First Experimental VST3 Release — QA Checklist

**Purpose:** test the limited current live VST3 slice before expanding instrument coverage.
**Status:** acceptance checklist; no host test is claimed complete by the existence of this document.
**Scope:** live monophonic audio-to-MIDI with maqam/tonic interpretation controls and MIDI note/pitch-bend output, plus only capture/export/routing features that pass the exact build and host checks below.

## Release identity

Record before testing:
- Git commit SHA:
- CI run URL and Windows job result:
- Artifact name and download date:
- Windows edition/build:
- DAW name and exact version:
- Audio interface / input source:
- VST3 scan path and plugin identifier:

## Gate A — build and package

- [ ] Windows CI build succeeds for the exact release commit.
- [ ] Native tests pass for the exact release commit.
- [ ] VSTGUI descriptor validation passes.
- [ ] The packaged VST3 bundle contains the plugin binary, `Contents/Resources/hms.uidesc`, and required module metadata.
- [ ] Architecture is x64 and package hash is recorded.
- [ ] No stale artifact from an earlier commit is used.
- [ ] Installer is not required for this experimental build unless a separately reviewed installer gate passes.

## Gate B — plugin discovery and actual editor

- [ ] DAW rescans the VST3 directory and discovers HMS.
- [ ] HMS loads without a missing-dependency or duplicate-plugin error.
- [ ] The actual custom VSTGUI editor opens (not only a generic mixer-effect panel).
- [ ] Maqam, tonic, tempo/host-sync and capture controls are visible and respond.
- [ ] Take list refresh, take selection, export dialog and export status controls respond.
- [ ] Close/reopen project and plugin; confirm stable state and no crash.

## Gate C — live MIDI keyboard-like behavior

- [ ] Configure the DAW to receive the plugin's VST3 MIDI/event output, or configure the documented Windows virtual MIDI route when that host path is used.
- [ ] Load a known simple instrument on the receiving MIDI track.
- [ ] Feed a clean monophonic humming/singing signal to HMS.
- [ ] Confirm MIDI notes reach the receiving instrument while performing, not only after export.
- [ ] Confirm note-off behavior, no stuck notes, and safe recovery after stopping playback, bypassing or closing the plugin.
- [ ] Confirm pitch-bend behavior and reset/center behavior.
- [ ] Record the exact routing and a short screen/audio capture as evidence.

**Important:** the Windows virtual endpoint named `HMS Virtual MIDI` must be created separately (for example with loopMIDI). A UI state reading `Connected` means the endpoint was opened; it does not prove that the DAW received or routed the MIDI.

## Gate D — maqam, timing and expressive performance

- [ ] Select maqam and tonic before performance.
- [ ] Test notes inside and outside the selected scale, including relevant quarter-tone behavior.
- [ ] Compare raw performance and interpreted output; note any unwanted correction.
- [ ] Test held notes, repeated notes, slides and vibrato.
- [ ] Compare host tempo sync with manual tempo.
- [ ] Record latency, missed notes, false notes and any audible/visible instability.

## Gate E — Takes and MIDI export

- [ ] Record at least two separate Takes with different tempo/maqam settings.
- [ ] Refresh the Takes list and verify metadata labels.
- [ ] Export a selected Take to a new MIDI file.
- [ ] Confirm the file opens in a DAW and contains the expected lead notes, tempo and supported pitch-bend/expression events.
- [ ] Verify that the current exporter is lead-only; do not expect generated accompaniment tracks.
- [ ] Confirm a failed export reports an error and does not corrupt an existing destination file.

## Known limitations — do not interpret as bugs in this release scope

- Instrument selector/profile entries are not instrument-specific audio recognition engines.
- Live analysis is monophonic; polyphonic and mixed-source transcription are not claimed.
- The VST Take UI currently exports the captured lead only. A separate background-worker API can export explicitly generated arrangement lanes, but no arrangement planner or VST UI action is connected to it yet.
- The offline arrangement engine is an early foundation and is not a complete style-aware universal arranger.
- Global instrument coverage is the long-term requirement and will be implemented in phases after first-build testing.

## Acceptance result

Mark each gate Pass / Fail / Not tested, attach logs and recordings, and retain the exact commit/artifact identity. Do not mark the release host-verified unless at least one named DAW completes Gates B, C and E successfully.
