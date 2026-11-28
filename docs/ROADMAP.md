# HMS — Engineering Roadmap

**Overall state:** Stage 0 — Foundation and research. A stage is not complete until exit evidence is recorded.

## Stage 0 — Foundation & Research
- [x] Independent HMS repository established.
- [x] Charter, architecture, module map, data flow, roadmap, decision log, research register, QA policy established.
- [ ] Inventory prototype artifacts with hashes and versions.
- [ ] Define measurable requirements and evaluation datasets.
- [ ] Research candidate audio, pitch, MIDI, plugin, and ML technologies and licenses.
- [ ] Approve UMEM v0 through an architecture decision record.

**Exit gate:** approved architecture, requirements, dependency shortlist, evaluation plan, and UMEM contract.

## Stage 1 — Offline Monophonic Voice-to-MIDI
- [ ] Audio import and controlled capture.
- [ ] Pitch estimates with confidence and voicing.
- [ ] Onset/offset and note-event inference.
- [ ] Initial UMEM implementation and MIDI export.
- [ ] Annotated test corpus and quantitative evaluation.
- [ ] Listening/editing review.

**Exit gate:** reproducible results on defined real and synthetic test sets; documented failure cases; MIDI verified in target DAW.

## Stage 2 — Maqam & Microtonal Intelligence
- [ ] Formal maqam/tonic/tuning representation.
- [ ] Quarter-tone and continuous-pitch handling.
- [ ] Strict / Expressive / Raw policies.
- [ ] Modulation and ambiguous-note handling.
- [ ] Microtonal MIDI strategy and compatibility tests.

## Stage 3 — Live Humming & MIDI
- [ ] Streaming input, bounded buffers, live analysis.
- [ ] Latency measurement on defined hardware/load.
- [ ] MIDI scheduling, recovery, long-run stability, overload tests.

## Stage 4 — Drawing-to-Music
- [ ] Coordinate/time mapping specification.
- [ ] Points, lines, curves, and gesture interpretation.
- [ ] Expression and maqam-aware mapping.
- [ ] Editable preview and export.

## Stage 5 — Polyphony & Vocal Harmony
- [ ] Multi-pitch/source-separation evaluation.
- [ ] Vocal harmony and voice assignment research.
- [ ] Confidence-aware event inference and benchmark.

## Stage 6 — Instrument Performance & DAW Expansion
- [ ] Instrument-specific articulation/expression mapping.
- [ ] FL Studio workflow verification.
- [ ] Additional DAW adapters where justified.
- [ ] Packaging, installation, compatibility matrix, release QA.

**Priority rule:** Do not begin broad production implementation before Stage 0 exit criteria are met. Isolated experiments are allowed if labeled experimental and kept out of the production baseline.
