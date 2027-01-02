# HMS MIDI Composer CLI

**Status:** Experimental offline command-line application built on the same core pipeline. This is the first directly runnable workflow; it is not yet the polished Studio GUI or installer.

## Build on Windows 11

From the HMS repository root, with the project toolchain and VST3 SDK dependencies available:

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DHMS_BUILD_VST3=OFF
cmake --build build --config Release --target hms-midi-compose
```

The executable is normally `build\\Release\\hms-midi-compose.exe` on Windows. The CI workflow also publishes Windows x64 and Linux x64 CLI binaries as downloadable artifacts after the full native test suite passes.

## Example

```powershell
.\\build\\Release\\hms-midi-compose.exe --input "C:\\MIDI\\song.mid" --output "C:\\MIDI\\song-HMS.mid" --track 1 --maqam bayati --tonic D
```

The track index is zero-based. First run `hms-midi-compose --input "C:\\MIDI\\song.mid" --list-tracks` to inspect track names, channels, programs and note counts, then pass the chosen index with `--track N`. Use `--help` to see supported options. The CLI supports eight initial maqam-scale presets, twelve tonic pitch classes, five starter groove presets, optional tempo override and switches to disable accompaniment lanes.

## Safety and output

- The input MIDI is read-only.
- The selected track is explicit; the CLI does not guess the melody track.
- Output is a new Type-1 MIDI file.
- Existing output files are never overwritten.
- The CLI writes to a temporary sibling file and renames it after a successful write.
- It uses local CPU processing only; no remote service or sample download is required.

## Important limits

This is an experimental command-line first release. The harmony and counter-melody algorithms are rule-based. The starter maqam scale-degree sets are approximate configurable presets and should be reviewed against the chosen regional tuning/variant. Raw MIDI pitch bends are warned about but not decoded into per-note microtonal offsets. The CLI does not yet use the local MIDI knowledge retriever to select patterns automatically, and it is not a replacement for the full Studio UI, preview/undo, installer or DAW integration.
