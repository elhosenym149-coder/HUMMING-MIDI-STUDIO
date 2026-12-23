#pragma once

#include "core/InstrumentProfile.h"
#include "core/PerformanceEventModel.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace hms::core {

enum class TrackRole : std::uint8_t {
    Lead, Bass, Chordal, Arpeggio, Pad, CounterMelody, Percussion
};

struct ArrangementSourceNote {
    std::int64_t samplePosition{0};
    std::int64_t durationSamples{0};
    int midiNote{60};
    std::uint8_t velocity{96};
    std::uint16_t articulation{0};
    double confidence{1.0};
};

struct TrackPlan {
    TrackRole role{TrackRole::Lead};
    InstrumentProfile instrument;
    // Chord tones are relative semitones from each source note. Defaults to a
    // minor triad; callers should supply tones from the detected/selected harmony.
    std::vector<int> chordIntervals{0, 3, 7};
    std::int64_t arpeggioStepSamples{11025};
    std::uint8_t velocityScale{100};
};

struct ArrangementTrack {
    TrackRole role{TrackRole::Lead};
    InstrumentProfile instrument;
    std::vector<PerformanceEvent> events;
};

struct ArrangementSummary {
    std::uint32_t sourceNotes{0};
    std::uint32_t generatedNotes{0};
    std::uint32_t rejectedOutOfRange{0};
};

// Deterministic worker-thread arrangement from explicit source notes and
// caller-supplied harmony intervals. No audio analysis or allocation occurs
// inside the real-time processor callback.
class MultiInstrumentArrangementEngine {
public:
    static bool render(const std::vector<ArrangementSourceNote>& source,
                       const std::vector<TrackPlan>& plans,
                       std::vector<ArrangementTrack>& output,
                       ArrangementSummary& summary) {
        output.clear();
        summary = {};
        for (const auto& n : source) {
            if (n.samplePosition < 0 || n.durationSamples <= 0 ||
                n.midiNote < 0 || n.midiNote > 127 || n.velocity > 127 ||
                !std::isfinite(n.confidence) || n.confidence < 0.0 || n.confidence > 1.0)
                return false;
        }
        summary.sourceNotes = static_cast<std::uint32_t>(source.size());
        for (const auto& p : plans) {
            const bool needsHarmony = p.role == TrackRole::Chordal ||
                p.role == TrackRole::Pad || p.role == TrackRole::Arpeggio ||
                p.role == TrackRole::CounterMelody;
            if (!p.instrument.isValid() || p.velocityScale > 200 ||
                static_cast<std::uint8_t>(p.role) > static_cast<std::uint8_t>(TrackRole::Percussion) ||
                (p.role == TrackRole::Arpeggio && p.arpeggioStepSamples <= 0) ||
                (needsHarmony && p.chordIntervals.empty())) return false;
            ArrangementTrack track;
            track.role = p.role;
            track.instrument = p.instrument;
            for (const auto& n : source) {
                std::vector<int> tones;
                switch (p.role) {
                    case TrackRole::Lead: tones = {n.midiNote}; break;
                    case TrackRole::Bass: tones = {n.midiNote - 24}; break;
                    case TrackRole::Percussion: tones = {n.midiNote}; break;
                    case TrackRole::Chordal:
                    case TrackRole::Pad:
                    case TrackRole::Arpeggio:
                    case TrackRole::CounterMelody:
                        for (int interval : p.chordIntervals) tones.push_back(n.midiNote + interval);
                        if (p.role == TrackRole::CounterMelody)
                            for (int& tone : tones) tone += 12;
                        break;
                }
                for (std::size_t i = 0; i < tones.size(); ++i) {
                    int mapped = 0;
                    if (!p.instrument.mapNote(tones[i], mapped)) {
                        ++summary.rejectedOutOfRange;
                        continue;
                    }
                    PerformanceEvent on;
                    on.kind = p.role == TrackRole::Percussion ? EventKind::PercussionHit : EventKind::Note;
                    on.origin = EventOrigin::Inferred;
                    on.samplePosition = n.samplePosition +
                        (p.role == TrackRole::Arpeggio ? static_cast<std::int64_t>(i) * p.arpeggioStepSamples : 0);
                    on.durationSamples = p.role == TrackRole::Arpeggio
                        ? std::max<std::int64_t>(1, n.durationSamples / static_cast<std::int64_t>(tones.size()))
                        : n.durationSamples;
                    on.pitchCents = mapped * 100.0;
                    on.velocity = static_cast<std::uint8_t>(std::min(127,
                        static_cast<int>(n.velocity) * static_cast<int>(p.velocityScale) / 100));
                    on.channel = p.instrument.midiChannel;
                    on.articulation = n.articulation;
                    on.confidence = n.confidence;
                    track.events.push_back(on);
                    ++summary.generatedNotes;
                }
            }
            std::stable_sort(track.events.begin(), track.events.end(),
                [](const PerformanceEvent& a, const PerformanceEvent& b) {
                    return a.samplePosition < b.samplePosition;
                });
            output.push_back(std::move(track));
        }
        return true;
    }
};

} // namespace hms::core
