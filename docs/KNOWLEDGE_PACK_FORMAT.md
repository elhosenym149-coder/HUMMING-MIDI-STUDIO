# HMS Knowledge Pack Manifest v1

**Status:** Implemented validation contract; runtime ingestion and retrieval are not implemented by this change.

## Purpose

A Knowledge Pack is a portable data bundle. HMS validates its manifest before a future local importer can index any records. The pack is not executable code and does not grant rights to source material.

Schema: [`schemas/knowledge-pack/knowledge-pack-manifest.schema.json`](../schemas/knowledge-pack/knowledge-pack-manifest.schema.json)

Validator: [`tools/validate_knowledge_pack.py`](../tools/validate_knowledge_pack.py)

## Required manifest fields

- `schema_version`: exactly `hms.knowledge_pack.manifest.v1`.
- `pack_id` and semantic `pack_version`.
- `source.repository` and `source.commit`, identifying the source snapshot used for export.
- `records`: independently identified musical knowledge records.

Every record carries:
- `record_id`, `kind`, `review_state`, `production_eligible`, optional confidence;
- `provenance.source_id`, with optional source URI/commit and evidence note;
- license status and explicit production-use permission;
- a `data` object containing the domain-specific musical content.

Unknown manifest, record, provenance, license and data fields are allowed so newer pack exporters can preserve information when older HMS validators inspect a pack. Importers must not discard fields they do not understand.

## Production eligibility gate

A record is eligible only when **all** conditions hold:

1. `review_state` is `approved`.
2. `license.status` is `verified`.
3. `license.production_use_allowed` is `true`.
4. An SPDX identifier or explicit license reference is present.
5. `production_eligible` is explicitly `true`.

A record with unknown/restricted rights, pending/research/disputed/rejected review, or no explicit production permission may remain in the research catalogue but cannot drive production suggestions. Claiming `production_eligible=true` without satisfying the gate makes the manifest invalid. The validator does not decide whether a license is legally compatible; the exporter/reviewer must make and document that decision.

## Record kinds

The v1 schema recognizes genre/style profiles, rhythm patterns, instrument patterns, melody grammars, maqam definitions, chord vocabularies, progression profiles, voicing rules, bass patterns, arrangement templates, ornament rules and phrase patterns.

## Validate a pack

From the repository root:

```powershell
python tools/validate_knowledge_pack.py examples/knowledge-packs/minimal-research-pack.json
```

The example is intentionally research-only and contains no production-eligible material. To require production records:

```powershell
python tools/validate_knowledge_pack.py path/to/manifest.json --require-production-records
```

The validator uses the pinned test-only `jsonschema` dependency already installed by the HMS Toolchain workflow. It does not add a runtime dependency to the VST3.

## Scope and next implementation boundary

This foundation validates a manifest and returns only records that pass the explicit eligibility gate. It does **not** yet:
- read or hash referenced MIDI/audio assets;
- download packs or access external repositories;
- verify license claims with a legal service;
- create a local search index or retrieve patterns;
- connect knowledge records to `MultiInstrumentArrangementEngine`;
- generate chords, counter-lines, variations or transformed MIDI.

Those are later implementation stages. The musical engine remains local and offline after a future approved pack import; no runtime dependency on `maqam-stream-ai` is introduced.
