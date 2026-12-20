# HMS FL Studio Integration

## Installer

The Windows setup can optionally install the FL Studio bridge and Piano Roll continuation script into the default FL Studio user-data folders. Leave the “FL Studio integration” task checked during setup if you want both scripts installed. If your FL Studio user-data folder was moved in FL Studio settings, install the scripts manually into that custom location using the paths below.

## Arrangement inventory bridge (read-only)

1. Copy `device_HMS_Bridge.py` into:
   `Documents/Image-Line/FL Studio/Settings/Hardware/HMS Bridge/device_HMS_Bridge.py`
2. In FL Studio open Options > MIDI Settings and select HMS Arrangement Bridge (user) as a controller type.
3. Open View > Script output and confirm the script initializes. The bridge writes:
   `Documents/Image-Line/FL Studio/Settings/HMS Bridge/hms_arrangement.json`
4. The inventory contains Channel Rack channels, exposed generator plugin names, Mixer assignments, colors, mute/solo state and Mixer track names. Each channel also receives a best-effort `destination_key` derived from its name, plugin, type and duplicate ordinal. This is not a persistent FL Studio GUID: use the current `channel_index` for the live project snapshot and re-read the inventory before every continuation.

The inventory is read-only. Name hints are lexical matches only, not audio recognition or verified plugin-preset identification. Unknown names receive a search icon. The bridge does not alter channels, routing, clips or notes. FL Studio Playlist tracks are clip lanes, not instrument tracks; Channel Rack channels represent instrument generators. HMS therefore treats the Channel Rack channel as the instrument destination and the Mixer track as routing context.

## Piano Roll continuation import

1. Copy `HMS_Import_Continuation.pyscript` into:
   `Documents/Image-Line/FL Studio/Settings/Piano roll scripts/HMS/HMS_Import_Continuation.pyscript`
2. Select the intended instrument channel in the Channel Rack and open its Piano Roll.
3. Provide `hms_midi_clip.json` in the HMS Bridge folder with schema 1.0.0:
   - `ticks_per_quarter`: positive integer
   - `notes`: objects with pitch (standard MIDI note), start_ticks, duration_ticks, optional velocity, pan, color, pitch_offset_tenths, slide and portamento.
4. Run the HMS import script in the open Piano Roll. It appends notes and never clears existing notes.

The importer subtracts 12 from standard MIDI pitch to match FL Studio's Piano Roll note numbering (FL note 48 is C4; MIDI note 60 is C4) and scales tick positions from source PPQ to project PPQ.

## Limits

- The bridge exports observed Channel Rack and Mixer metadata. Destination keys are best-effort identifiers, not host-issued persistent IDs; duplicate channels can change identity if their ordering changes. It does not infer instruments from audio, read existing note contents, inspect proprietary sample-library patches, or identify every Playlist clip's generator.
- The Piano Roll importer is an offline append path, not live MIDI streaming. It does not yet import pitch-bend curves or MPE; pitch_offset_tenths is a static fine offset only.
- Written against Image-Line's documented APIs; not yet run inside the user's FL Studio installation.

## Machine-readable contracts

- MIDI clip schema: `schemas/hms_midi_clip.schema.json`
- Arrangement inventory schema: `schemas/hms_arrangement.schema.json`
- Example MIDI clip payload: `examples/hms_midi_clip.example.json`

## Official API references

- Image-Line [MIDI Scripting API](https://www.image-line.com/fl-studio-learning-content/fl-studio-online-manual/html/midi_scripting.htm) — Channel Rack, plugin, Mixer, refresh and project-load callbacks.
- Image-Line [Piano Roll Scripting API](https://www.image-line.com/fl-studio-learning-content/fl-studio-online-manual/html/pianoroll_scripting_api.htm) — note objects, PPQ, ScriptDialog and append operations.
- Image-Line [Playlist overview](https://www.image-line.com/fl-studio-learning-content/fl-studio-online-manual-de/html/playlist.htm) — Playlist clip lanes are not bound to one instrument channel by default.
