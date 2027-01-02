# HMS Knowledge Library → Composer workflow

**Status:** Experimental offline orchestration utility. It connects the existing
local MIDI index/retriever to the hms-midi-compose executable. It is not yet a
Studio GUI feature or an automatic style-learning engine.

## What it does

1. Reads a user-created MIDI knowledge index and a separate local rights registry.
2. Searches for a matching source track using role, tempo, meter and pitch-range constraints.
3. Re-verifies the source file SHA-256 before it can be used.
4. Selects the highest-ranked match only when the rights registry explicitly
   marks it approved, license-verified and permitted for production use.
5. Calls the native HMS composer with the matched source file and track index.
6. Exports a new Type-1 MIDI file. The source remains read-only and the native
   composer refuses to overwrite an existing output file.

Research-only records are never passed to the composer by this utility. There is
no implicit license grant for free or downloaded MIDI.

## Example (Windows PowerShell)

```powershell
python tools\hms_knowledge_library_compose.py `
  --index "D:\HMS-Library\midi-index.json" `
  --rights-registry "D:\HMS-Library\rights-registry.json" `
  --composer ".\hms-midi-compose.exe" `
  --output "D:\Exports\HMS-arrangement.mid" `
  --role melody --tempo 112 --meter 4/4 `
  --maqam bayati --tonic D --groove maqsum
```

The role value must exactly match an indexed role_candidate. If no production-
approved record matches, the utility exits without launching the composer. The
source path stored in the index must still be accessible on the current machine.

## Current limitations

- This first bridge uses one retrieved source track as the composition input; it
  does not yet retrieve and combine multiple independent patterns for chords,
  bass, percussion and counter-melody.
- Retrieval ranking is metadata-based, not a learned musical-style model.
- Rights approval is a manual local registry decision; the utility does not
  validate legal claims beyond enforcing the recorded gate.
- The maqam and groove presets remain the experimental presets documented by the
  native CLI.
- This tool is offline and does not download library content.
