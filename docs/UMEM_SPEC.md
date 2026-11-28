# HMS — Universal Musical Event Model (UMEM) v0

**Version:** Conceptual proposal 0.1  
**Status:** Proposed contract for architecture review; not frozen and not implemented.

 > A detailed semantics proposal has since been drafted in [UMEM_CONTRACT_DECISIONS.md](UMEM_CONTRACT_DECISIONS.md), with a review-only JSON Schema and example in [UMEM_SCHEMA_DRAFT.md](UMEM_SCHEMA_DRAFT.md). That document proposes cents relative to A4, nanosecond timeline coordinates, curve ownership, event lifecycle, confidence/provenance rules, MIDI projection boundaries, and JSON serialization. It remains a review draft pending ADR approval and schema tests.

## 1. Purpose
UMEM is the canonical, DAW-independent representation between analysis/interpretation engines and musical output. It preserves what was observed, inferred, and interpreted. MIDI is an output target, not the only internal truth.

## 2. Design principles
1. Preserve raw observations separately from interpreted events.
2. Support continuous pitch, not only integer MIDI keys.
3. Make time units and coordinate systems explicit.
4. Preserve uncertainty, provenance, and processing configuration.
5. Represent expression as time-varying data.
6. Keep the core independent of UI, plugin SDK, and sound engine.
7. Version serialized documents and define migration rules.

## 3. Document envelope
A UMEM document conceptually contains:
- schema_version: serialized contract version.
- document_id: stable unique identifier.
- source: audio, drawing, MIDI, or other origin metadata.
- timebase: declared time coordinate and units.
- tempo_map and meter_map: optional musical-time context.
- tracks: ordered musical lanes/voices.
- events: notes and non-note musical/control events.
- interpretation: maqam, tonic, tuning, policy, and model/configuration references.
- provenance: processing history and source links.

## 4. Time model
Distinguish source time, performance time, and optional musical time. Every timestamp must declare or inherit an unambiguous timebase. Conversion between seconds, samples, ticks, and beats must not occur implicitly. Sample positions include source sample-rate context.

## 5. Pitch model
Pitch is continuous. The canonical value must support quarter-tones and finer intonation. An optional MIDI key is a compatibility hint, not authoritative pitch truth.

A pitch sample may carry time, continuous pitch and unit, optional MIDI key approximation, confidence/validity, and source-analysis reference. The exact canonical pitch unit (frequency, cents relative to a reference, or another representation) remains an open ADR decision.

## 6. Event types
- note: start/end, pitch trajectory, velocity/dynamics, articulation.
- pitch_curve: continuous pitch movement not adequately represented by a static key.
- control_curve: time-varying expressive/control parameter.
- marker: phrase/section/annotation boundary.
- tempo and meter: timeline context.
- candidate: optional analysis-stage hypothesis, not necessarily exported.

A note may own pitch/expression curves. The schema must prevent duplicated or conflicting ownership when curves are also standalone events.

## 7. Track and voice semantics
Tracks represent logical lanes or sources. A track may include stable ID/name, role (lead, harmony, bass, accompaniment, gesture), voice/source identity when known, optional instrument/performance profile, and output routing hints. Track identity is not automatically a MIDI channel; output adapters choose channel allocation.

## 8. Maqam and tuning context
Interpretation metadata may include maqam identifier and versioned definition, tonic/reference pitch, tuning profile and interval mapping, modulation hypotheses, Strict / Expressive / Raw policy, confidence, and explanatory notes. Raw pitch remains available. A maqam label does not imply every note was snapped to a scale.

## 9. Expression
Support time-varying pitch bend/continuous pitch, amplitude/dynamics, vibrato descriptors, articulation hints, controller-like parameters, and per-note expression independent of MIDI channel assumptions. Values must define units/ranges and interpolation semantics.

## 10. Confidence and provenance
Confidence is method-specific and is not automatically a calibrated probability. Store value and scale, confidence type (pitch, voicing, onset, event, maqam), method/model and version, source interval/reference, processing configuration, and optional uncertainty reasons.

## 11. MIDI projection
A MIDI adapter maps UMEM to target capabilities: basic note-on/off; pitch bend and channel allocation; MPE or other per-note expression where supported; documented fallback/quantization where unsupported. Projection reports lossy conversions and never mutates source UMEM.

## 12. Illustrative example (not a finalized serialization schema)
~~~json
{
  "schema_version": "0.1-draft",
  "document_id": "example-document",
  "timebase": { "kind": "seconds", "unit": "s" },
  "tracks": [{
    "id": "lead-1",
    "role": "lead",
    "events": [{
      "id": "event-1",
      "type": "note",
      "start": 0.42,
      "duration": 0.68,
      "pitch": {
        "continuous": { "value": 440.0, "unit": "Hz" },
        "midi_key_hint": 69
      },
      "confidence": {
        "kind": "pitch",
        "value": 0.91,
        "scale": "0..1",
        "calibrated_probability": false
      },
      "provenance": {
        "source_id": "audio-source-1",
        "algorithm": "pitch-engine",
        "algorithm_version": "unassigned"
      }
    }]
  }]
}
~~~

## 13. Decisions required before schema freeze
Detailed proposals and their rationale are maintained in UMEM_CONTRACT_DECISIONS.md. Remaining review items include signed timestamp semantics, mandatory source sample references, exact validator implementation, and whether cubic interpolation belongs in v0.

## 14. Acceptance tests for UMEM v0
- Round-trip serialization preserves defined fields.
- Continuous pitch survives without integer-note quantization.
- Time conversion is explicit and deterministic.
- Raw and interpreted pitch coexist without destructive overwrite.
- Provenance and uncertainty survive transformations.
- MIDI projection reports unsupported/lossy expression.
- Core model builds/tests without UI or DAW SDK dependencies.
