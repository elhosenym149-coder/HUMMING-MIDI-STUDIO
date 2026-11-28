# HMS — Architecture Decision Log

## ADR-0001 — Independent repository and product identity
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** HMS owns its repository, architecture, dependencies, tests, release history, and roadmap.
- **Rationale:** HMS focuses on humming/voice and drawing to expressive MIDI; MAI focuses on MIDI composition and musical knowledge/recipes.
- **Consequences:** HMS is not a MAI fork, branch, or subdirectory. MAI is a research reference only; no automatic code or dependency transfer.

## ADR-0002 — Evidence-based implementation status
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** Classify work as proposed, researched, implemented, built, tested, or verified.
- **Consequences:** A successful build does not prove musical accuracy, real-time performance, or DAW compatibility. Evidence must be recorded.

## ADR-0003 — UMEM as canonical musical boundary
- **Status:** Accepted direction; detailed schema pending | **Date:** 2026-11-28
- **Decision:** Preserve continuous pitch, microtonal behavior, expression, timing, confidence, and provenance before MIDI translation.
- **Consequences:** Review UMEM v0 before freezing production interfaces.

## ADR-0004 — Separate live and offline execution policies
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** Share domain contracts but allow different algorithms, buffering, look-ahead, and scheduling.
- **Consequences:** Measure live latency; never infer it from offline benchmarks or documentation estimates.

## ADR-0005 — FL Studio as first DAW target
- **Status:** Accepted | **Date:** 2026-11-28
- **Decision:** Validate FL Studio first; other DAWs are later targets.
- **Consequences:** Compatibility claims require tests in a recorded FL Studio environment.

## ADR-0006 — UMEM v0 conceptual proposal
- **Status:** Proposed; not frozen | **Date:** 2026-11-28
- **Decision:** Use the UMEM v0 proposal as the working design baseline for requirements decomposition and prototype evaluation.
- **Rationale:** HMS needs a DAW-independent representation that preserves continuous pitch, time semantics, expression, uncertainty, and provenance.
- **Consequences:** This proposal does not authorize production implementation against an unstable schema. Canonical pitch unit, timebase, curve ownership/interpolation, event lifecycle, serialization, and MIDI projection remain open decisions. Resolve them through review and explicit follow-up ADRs before freezing interfaces.

## Pending decisions
- UMEM canonical time and pitch representation.
- Curve ownership/interpolation and event hypothesis lifecycle.
- Microtonal MIDI transport: MPE, pitch bend/channel allocation, fallback.
- Technology stack and plugin framework.
- Audio analysis algorithms and evaluation corpus.
- Cross-platform build matrix and supported operating systems.
