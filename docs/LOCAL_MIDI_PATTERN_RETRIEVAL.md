# HMS Local MIDI Pattern Retrieval

**Status:** Experimental local search CLI over the content-based MIDI index. It does not download files and does not yet inject patterns directly into the VST3 runtime.

## Build the source index

```powershell
python tools/midi_knowledge_indexer.py "D:\\MIDI-Libraries" --output build\\midi-library-index.json
```

## Search for suitable patterns

```powershell
python tools/midi_knowledge_retriever.py build\\midi-library-index.json --role monophonic_or_melodic_candidate --tempo 120 --meter 4/4 --pitch-min 48 --pitch-max 84 --include-research --output build\\matches.json
```

The search ranks indexed tracks using content-derived role candidates, tempo, meter, pitch range and note count. It returns the original source path, SHA-256, track index and suitability reasons so the user can explicitly select a track in the MIDI import workflow.

## Rights gate

The indexer marks all files as unknown-license and not production-eligible. Production search returns only records that have a separate manually reviewed rights-registry entry with all of:
- review_state = approved;
- production_eligible = true;
- license_status = verified;
- production_use_allowed = true;
- SPDX ID or explicit license reference.

Research-only search requires `--include-research`; results remain marked `production_eligible: false` and must not drive production generation. The tool does not infer a license from a free download.

The optional local rights registry uses schema version `hms.midi_rights_registry.v1`, with its contract in [midi-rights-registry.v1.schema.json](../schemas/knowledge-pack/midi-rights-registry.v1.schema.json) and an empty starter template at [midi-rights-registry-template.json](../examples/knowledge-packs/midi-rights-registry-template.json). It maps source SHA-256 values to reviewed rights records. The source hash is rechecked before a match is returned, so a stale index entry is skipped if the file has changed.

## Current limitations

The first retriever ranks track metadata; it does not yet extract and adapt full note patterns from the library, build a persistent runtime vector index, or retrieve approved maqam/style grammar from Knowledge Packs. Search results can be used to select a source MIDI track for the existing import/compose workflow. Local index and rights-registry files are user-managed and should be backed up with their source collection.
