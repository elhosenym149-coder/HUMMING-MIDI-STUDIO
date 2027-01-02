# HMS Standard MIDI File Reader

**Status:** Experimental C++ Standard MIDI File Type 0/1 parser; no UI file picker is connected yet.

## Supported input

- Standard MIDI File format 0 and 1;
- PPQN time division (SMPTE timing is rejected explicitly);
- track names, channel/program assignments, note on/off, pitch-bend events, tempo changes and time signatures;
- running status and SysEx event skipping;
- multiple channels/tracks and tempo-aware tick-to-sample conversion.

The reader converts note start/end ticks into sample positions using the global tempo map and a caller-selected sample rate. It returns each imported track separately, with channel and program metadata, so the caller can choose a melody track instead of merging every track blindly.

## Safety

- In-memory parser only; no file-system access.
- Configurable file, track and note limits.
- Rejects malformed chunk lengths, invalid VLQs, invalid running status, unsupported system statuses, unsupported format and SMPTE timing.
- Source bytes are never changed.
- Pitch-bend events are retained as raw 14-bit events, but are not yet converted into per-note microtonal cents.

## Current limitations

The first version does not yet decode sustain pedal into note durations, RPN pitch-bend sensitivity, MPE zones, per-note expression, key signatures or all controller semantics. It does not automatically decide which imported track is the melody. The user/Studio UI must select the track and inspect warnings before passing its notes to the maqam transformer or composition pipeline.
