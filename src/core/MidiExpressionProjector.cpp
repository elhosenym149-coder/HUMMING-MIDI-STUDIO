#include "core/MidiExpressionProjector.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace hms::core {
namespace {
constexpr double kA4MidiCents = 6900.0;

int nearestNote(double cents) noexcept {
    return static_cast<int>(std::lround(cents / 100.0));
}

std::uint16_t bendValue(double cents, int note, int range) noexcept {
    const double offset = cents - static_cast<double>(note) * 100.0;
    const double normalized = std::clamp(offset /
        (100.0 * static_cast<double>(range)), -1.0, 1.0);
    return static_cast<std::uint16_t>(std::clamp(
        std::lround(8192.0 + normalized * 8191.0), 0L, 16383L));
}

bool safeEventEnd(const PerformanceEvent& event, std::int64_t& end,
                  bool minimumOneSample) noexcept {
    const long double rounded = std::round(
        static_cast<long double>(event.durationSamples));
    const long double minimum = minimumOneSample ? 1.0L : 0.0L;
    const long double duration = std::max(minimum, rounded);
    const long double maximum = static_cast<long double>(
        std::numeric_limits<std::int64_t>::max());
    if (duration > maximum - static_cast<long double>(event.samplePosition))
        return false;
    end = event.samplePosition + static_cast<std::int64_t>(duration);
    return true;
}

int priority(MidiProjectionKind kind) noexcept {
    switch (kind) {
    case MidiProjectionKind::NoteOff: return 0;
    // Controller setup (including RPN bend sensitivity) must precede pitch bend.
    case MidiProjectionKind::ControlChange: return 1;
    case MidiProjectionKind::PitchBend: return 2;
    case MidiProjectionKind::NoteOn: return 3;
    }
    return 4;
}
}

bool MidiExpressionProjector::project(
    const PerformanceTake& take, std::vector<MidiProjectionEvent>& output,
    MidiProjectionSummary& summary, const MidiProjectionConfig& cfg) {
    summary = {};
    if (!take.isValid() || cfg.channel > 15 || cfg.velocity < 1 ||
        cfg.velocity > 127 || cfg.pitchBendRangeSemitones < 1 ||
        cfg.pitchBendRangeSemitones > 24 ||
        cfg.expressionController > 127 || cfg.vibratoController > 127 ||
        !std::isfinite(cfg.minimumConfidence) || cfg.minimumConfidence < 0.0 ||
        cfg.minimumConfidence > 1.0) return false;

    std::vector<MidiProjectionEvent> projected;
    projected.reserve(take.events.size() * 2);
    struct NoteSpan { std::int64_t start; std::int64_t end; int note; std::uint16_t staticBend; double confidence; };
    std::vector<NoteSpan> notes;
    notes.reserve(take.events.size());

    for (const auto& event : take.events) {
        if (event.confidence < cfg.minimumConfidence) continue;
        if (event.kind == EventKind::Note || event.kind == EventKind::PercussionHit) {
            // Bound before rounding/casting: valid event records may contain
            // finite but astronomically large pitch values.
            if (event.pitchCents < -49.0 || event.pitchCents > 12749.0) continue;
            const int note = nearestNote(event.pitchCents);
            if (note < 0 || note > 127) continue;
            std::int64_t end = 0;
            if (!safeEventEnd(event, end, true)) {
                summary = {};
                return false;
            }
            const auto staticBend = bendValue(event.pitchCents, note,
                cfg.pitchBendRangeSemitones);
            notes.push_back({event.samplePosition, end, note, staticBend, event.confidence});
            projected.push_back({MidiProjectionKind::NoteOn, event.samplePosition,
                cfg.channel, static_cast<std::uint8_t>(note),
                static_cast<std::uint16_t>(event.velocity == 0 ? cfg.velocity : event.velocity),
                event.confidence});
            projected.push_back({MidiProjectionKind::NoteOff, end, cfg.channel,
                static_cast<std::uint8_t>(note), 0, event.confidence});
            ++summary.notes;
        }
    }

    // Pitch bend is channel-wide in standard MIDI. Overlapping notes on
    // one channel can share a bend only when their static offsets agree.
    for (std::size_t i = 0; i < notes.size(); ++i) {
        for (std::size_t j = i + 1; j < notes.size(); ++j) {
            const bool overlap = notes[i].start < notes[j].end &&
                                 notes[j].start < notes[i].end;
            if (overlap && notes[i].staticBend != notes[j].staticBend) return false;
        }
    }

    // A channel-wide expressive bend cannot belong to one note while
    // another note is sounding on that same channel. Reject ambiguous overlap.
    for (const auto& event : take.events) {
        if (event.kind != EventKind::Pitch ||
            event.confidence < cfg.minimumConfidence) continue;
        std::size_t activeNotes = 0;
        for (const auto& note : notes) {
            if (event.samplePosition >= note.start &&
                event.samplePosition < note.end) ++activeNotes;
        }
        if (activeNotes > 1) {
            summary = {};
            return false;
        }
    }

    // Emit static note bends only after collecting every note span, so reset
    // decisions account for notes that begin later but overlap the current one.
    for (const auto& note : notes) {
        if (note.staticBend == 8192) continue;
        projected.push_back({MidiProjectionKind::PitchBend, note.start,
            cfg.channel, 0, note.staticBend, note.confidence});
        const bool sameBendContinues = std::any_of(
            notes.begin(), notes.end(), [&](const NoteSpan& active) {
                return active.staticBend == note.staticBend &&
                    active.start < note.end && active.end > note.end;
            });
        if (!sameBendContinues) {
            projected.push_back({MidiProjectionKind::PitchBend, note.end,
                cfg.channel, 0, 8192, note.confidence});
            ++summary.pitchBends;
        }
        ++summary.pitchBends;
    }

    for (const auto& event : take.events) {
        if (event.confidence < cfg.minimumConfidence) continue;
        if (event.kind == EventKind::Pitch) {
            const auto it = std::find_if(notes.begin(), notes.end(), [&](const NoteSpan& n) {
                return event.samplePosition >= n.start && event.samplePosition < n.end;
            });
            if (it == notes.end()) continue;
            projected.push_back({MidiProjectionKind::PitchBend, event.samplePosition,
                cfg.channel, 0, bendValue(event.pitchCents, it->note,
                                          cfg.pitchBendRangeSemitones), event.confidence});
            ++summary.pitchBends;
        } else if (event.kind == EventKind::Dynamics) {
            const auto value = static_cast<std::uint16_t>(std::clamp(
                std::lround(std::clamp(event.value, 0.0, 1.0) * 127.0), 0L, 127L));
            projected.push_back({MidiProjectionKind::ControlChange, event.samplePosition,
                cfg.channel, cfg.expressionController, value, event.confidence});
            ++summary.controlChanges;
        } else if (event.kind == EventKind::Articulation &&
                   event.articulation == static_cast<std::uint16_t>(ArticulationKind::Vibrato)) {
            const auto value = static_cast<std::uint16_t>(std::clamp(
                std::lround(std::clamp(event.value / 100.0, 0.0, 1.0) * 127.0),
                0L, 127L));
            projected.push_back({MidiProjectionKind::ControlChange, event.samplePosition,
                cfg.channel, cfg.vibratoController, value, event.confidence});
            ++summary.controlChanges;
            std::int64_t end = 0;
            if (!safeEventEnd(event, end, false)) {
                summary = {};
                return false;
            }
            projected.push_back({MidiProjectionKind::ControlChange, end,
                cfg.channel, cfg.vibratoController, 0, event.confidence});
            ++summary.controlChanges;
        }
    }

    const bool hasPitchBend = std::any_of(projected.begin(), projected.end(),
        [](const MidiProjectionEvent& event) {
            return event.kind == MidiProjectionKind::PitchBend;
        });
    if (hasPitchBend) {
        // MIDI 1.0 pitch-bend sensitivity is receiver state. Explicitly set
        // RPN 0,0 so the bend range used by the projector matches the receiver.
        const std::uint8_t rpnControllers[] = {101, 100, 6, 38, 101, 100};
        const std::uint16_t rpnValues[] = {0, 0, cfg.pitchBendRangeSemitones, 0, 127, 127};
        for (std::size_t i = 0; i < 6; ++i) {
            projected.push_back({MidiProjectionKind::ControlChange, 0,
                cfg.channel, rpnControllers[i], rpnValues[i], 1.0});
        }
        summary.controlChanges += 6;
    }

    std::stable_sort(projected.begin(), projected.end(),
        [](const MidiProjectionEvent& a, const MidiProjectionEvent& b) {
            if (a.samplePosition != b.samplePosition)
                return a.samplePosition < b.samplePosition;
            return priority(a.kind) < priority(b.kind);
        });
    output.swap(projected);
    return true;
}


bool MidiExpressionProjector::project(
    const PerformanceTake& take, const InstrumentProfile& instrument,
    std::vector<MidiProjectionEvent>& output, MidiProjectionSummary& summary,
    double minimumConfidence) {
    if (!instrument.isValid() || !std::isfinite(minimumConfidence) ||
        minimumConfidence < 0.0 || minimumConfidence > 1.0) return false;

    if (!instrument.supportsPitchBend) {
        for (const auto& event : take.events) {
            if ((event.kind == EventKind::Note ||
                 event.kind == EventKind::PercussionHit) &&
                event.confidence >= minimumConfidence &&
                event.pitchCents >= -49.0 && event.pitchCents <= 12749.0) {
                const double nearestCents = std::round(event.pitchCents / 100.0) * 100.0;
                if (std::abs(event.pitchCents - nearestCents) > 0.5) return false;
            }
            if (event.kind == EventKind::Pitch &&
                event.confidence >= minimumConfidence) {
                const auto active = std::find_if(take.events.begin(), take.events.end(),
                    [&](const PerformanceEvent& note) {
                        if ((note.kind != EventKind::Note &&
                             note.kind != EventKind::PercussionHit) ||
                            note.confidence < minimumConfidence ||
                            note.pitchCents < -49.0 || note.pitchCents > 12749.0)
                            return false;
                        std::int64_t end = 0;
                        return safeEventEnd(note, end, true) &&
                            event.samplePosition >= note.samplePosition &&
                            event.samplePosition < end;
                    });
                if (active != take.events.end() &&
                    bendValue(event.pitchCents, nearestNote(active->pitchCents),
                              instrument.pitchBendRangeSemitones) != 8192)
                    return false;
            }
        }
    }

    MidiProjectionConfig config;
    config.channel = instrument.midiChannel;
    config.pitchBendRangeSemitones = instrument.pitchBendRangeSemitones;
    config.expressionController = instrument.expressionController;
    config.vibratoController = instrument.modulationController;
    config.minimumConfidence = minimumConfidence;

    std::vector<MidiProjectionEvent> projected;
    MidiProjectionSummary localSummary;
    if (!project(take, projected, localSummary, config)) return false;

    struct MappedNoteSpan {
        std::int64_t start{0};
        std::int64_t end{0};
        int sourceNote{0};
        std::uint16_t staticBend{8192};
        double confidence{1.0};
    };
    std::vector<MappedNoteSpan> mappedNotes;
    mappedNotes.reserve(take.events.size());
    for (const auto& sourceEvent : take.events) {
        if ((sourceEvent.kind != EventKind::Note &&
             sourceEvent.kind != EventKind::PercussionHit) ||
            sourceEvent.confidence < minimumConfidence ||
            sourceEvent.pitchCents < -49.0 || sourceEvent.pitchCents > 12749.0)
            continue;
        const int sourceNote = nearestNote(sourceEvent.pitchCents);
        int mappedNote = 0;
        if (sourceNote < 0 || sourceNote > 127 ||
            !instrument.mapNote(sourceNote, mappedNote)) continue;
        std::int64_t end = 0;
        if (!safeEventEnd(sourceEvent, end, true)) {
            summary = {};
            return false;
        }
        mappedNotes.push_back({sourceEvent.samplePosition, end, sourceNote,
            bendValue(sourceEvent.pitchCents, sourceNote,
                      instrument.pitchBendRangeSemitones),
            sourceEvent.confidence});
    }

    std::vector<MidiProjectionEvent> compatible;
    compatible.reserve(projected.size() + mappedNotes.size() * 2);
    for (auto event : projected) {
        // Rebuild bends from the notes that survived profile range mapping.
        // This prevents orphan bends and resets being held by notes that were dropped.
        if (event.kind == MidiProjectionKind::PitchBend) continue;
        if (event.kind == MidiProjectionKind::NoteOn ||
            event.kind == MidiProjectionKind::NoteOff) {
            int mapped = 0;
            if (!instrument.mapNote(static_cast<int>(event.data1), mapped)) {
                if (event.kind == MidiProjectionKind::NoteOn && localSummary.notes > 0)
                    --localSummary.notes;
                continue;
            }
            event.data1 = static_cast<std::uint8_t>(mapped);
        } else if (event.kind == MidiProjectionKind::ControlChange) {
            if (!instrument.supportsPitchBend &&
                (event.data1 == 101 || event.data1 == 100 ||
                 event.data1 == 6 || event.data1 == 38)) continue;
            if (event.data1 == instrument.expressionController &&
                !instrument.supportsExpression) continue;
            if (event.data1 == instrument.modulationController &&
                !instrument.supportsModulation) continue;
        }
        event.channel = instrument.midiChannel;
        compatible.push_back(event);
    }

    if (instrument.supportsPitchBend) {
        for (const auto& note : mappedNotes) {
            if (note.staticBend == 8192) continue;
            compatible.push_back({MidiProjectionKind::PitchBend, note.start,
                instrument.midiChannel, 0, note.staticBend, note.confidence});
            const bool sameBendContinues = std::any_of(
                mappedNotes.begin(), mappedNotes.end(), [&](const MappedNoteSpan& active) {
                    return active.staticBend == note.staticBend &&
                        active.start < note.end && active.end > note.end;
                });
            if (!sameBendContinues) {
                compatible.push_back({MidiProjectionKind::PitchBend, note.end,
                    instrument.midiChannel, 0, 8192, note.confidence});
            }
        }
        for (const auto& sourceEvent : take.events) {
            if (sourceEvent.kind != EventKind::Pitch ||
                sourceEvent.confidence < minimumConfidence) continue;
            const auto active = std::find_if(mappedNotes.begin(), mappedNotes.end(),
                [&](const MappedNoteSpan& note) {
                    return sourceEvent.samplePosition >= note.start &&
                           sourceEvent.samplePosition < note.end;
                });
            if (active == mappedNotes.end()) continue;
            compatible.push_back({MidiProjectionKind::PitchBend,
                sourceEvent.samplePosition, instrument.midiChannel, 0,
                bendValue(sourceEvent.pitchCents, active->sourceNote,
                          instrument.pitchBendRangeSemitones),
                sourceEvent.confidence});
        }
    }

    const bool hasCompatibleBend = std::any_of(
        compatible.begin(), compatible.end(), [](const MidiProjectionEvent& event) {
            return event.kind == MidiProjectionKind::PitchBend;
        });
    if (!hasCompatibleBend) {
        // Remove only the exact RPN 0,0 setup sequence injected by the base projector.
        const std::uint8_t controllers[] = {101, 100, 6, 38, 101, 100};
        const std::uint16_t values[] = {0, 0,
            instrument.pitchBendRangeSemitones, 0, 127, 127};
        std::size_t match = 0;
        compatible.erase(std::remove_if(compatible.begin(), compatible.end(),
            [&](const MidiProjectionEvent& event) {
                if (event.kind != MidiProjectionKind::ControlChange ||
                    event.samplePosition != 0 || match >= 6 ||
                    event.data1 != controllers[match] || event.data2 != values[match])
                    return false;
                ++match;
                return true;
            }), compatible.end());
    }

    // Translate explicit articulation events through the selected instrument's
    // articulation map. A zero-value reset is emitted at the articulation end.
    for (const auto& sourceEvent : take.events) {
        const bool explicitArticulation = sourceEvent.kind == EventKind::Articulation;
        const bool noteArticulation = sourceEvent.kind == EventKind::Note &&
            sourceEvent.articulation != static_cast<std::uint16_t>(ArticulationKind::None);
        if ((!explicitArticulation && !noteArticulation) ||
            sourceEvent.confidence < minimumConfidence) continue;
        const auto* route = instrument.routeArticulation(sourceEvent.articulation);
        if (!route) continue;
        MidiProjectionEvent start{MidiProjectionKind::ControlChange,
            sourceEvent.samplePosition, instrument.midiChannel, route->controller,
            route->value, sourceEvent.confidence};
        compatible.push_back(start);
        if (sourceEvent.durationSamples > 0.0) {
            std::int64_t end = 0;
            if (!safeEventEnd(sourceEvent, end, false)) {
                summary = {};
                return false;
            }
            compatible.push_back({MidiProjectionKind::ControlChange, end,
                instrument.midiChannel, route->controller, 0, sourceEvent.confidence});
        }
    }
    std::stable_sort(compatible.begin(), compatible.end(),
        [](const MidiProjectionEvent& a, const MidiProjectionEvent& b) {
            if (a.samplePosition != b.samplePosition)
                return a.samplePosition < b.samplePosition;
            return priority(a.kind) < priority(b.kind);
        });
    localSummary.pitchBends = static_cast<std::uint32_t>(std::count_if(
        compatible.begin(), compatible.end(), [](const MidiProjectionEvent& e) {
            return e.kind == MidiProjectionKind::PitchBend;
        }));
    localSummary.controlChanges = static_cast<std::uint32_t>(std::count_if(
        compatible.begin(), compatible.end(), [](const MidiProjectionEvent& e) {
            return e.kind == MidiProjectionKind::ControlChange;
        }));
    output.swap(compatible);
    summary = localSummary;
    return true;
}

} // namespace hms::core
