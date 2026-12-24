#pragma once

#include "core/MultiInstrumentArrangementEngine.h"
#include "core/MidiExpressionProjector.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace hms::core {

struct TrackMidiProjection {
    TrackRole role{TrackRole::Lead};
    std::string instrumentId;
    std::string instrumentName;
    std::uint8_t channel{0};
    std::uint8_t pitchBendRangeSemitones{2};
    std::vector<MidiProjectionEvent> events;
    MidiProjectionSummary summary;
};

struct MultiTrackMidiProjectionSummary {
    std::uint32_t tracks{0};
    std::uint32_t notes{0};
    std::uint32_t pitchBends{0};
    std::uint32_t controlChanges{0};
};

// Worker-thread bridge from generated arrangement lanes to instrument-aware
// MIDI event streams. Output is transactional: invalid input leaves output
// unchanged and no partial track set is published.
class MultiTrackMidiProjector {
public:
    static bool project(const std::vector<ArrangementTrack>& arrangement,
                        double sampleRate,
                        std::vector<TrackMidiProjection>& output,
                        MultiTrackMidiProjectionSummary& summary,
                        double minimumConfidence = 0.0) {
        if (!std::isfinite(sampleRate) || sampleRate < 8000.0 ||
            sampleRate > 384000.0 || !std::isfinite(minimumConfidence) ||
            minimumConfidence < 0.0 || minimumConfidence > 1.0)
            return false;

        std::vector<TrackMidiProjection> projected;
        projected.reserve(arrangement.size());
        MultiTrackMidiProjectionSummary total{};
        for (const auto& sourceTrack : arrangement) {
            if (!sourceTrack.instrument.isValid()) return false;
            PerformanceTake take;
            take.sampleRate = sampleRate;
            take.events = sourceTrack.events;
            if (!take.normalize()) return false;

            TrackMidiProjection track;
            track.role = sourceTrack.role;
            track.instrumentId = sourceTrack.instrument.id;
            track.instrumentName = sourceTrack.instrument.displayName;
            track.channel = sourceTrack.instrument.midiChannel;
            track.pitchBendRangeSemitones = sourceTrack.instrument.pitchBendRangeSemitones;
            // Arrangement events already contain the profile-mapped MIDI pitch.
            // Preserve bend/controller capabilities but prevent applying octave
            // transposition a second time during final event projection.
            auto projectionProfile = sourceTrack.instrument;
            projectionProfile.octaveTranspose = 0;
            if (!MidiExpressionProjector::project(
                    take, projectionProfile, track.events,
                    track.summary, minimumConfidence))
                return false;

            ++total.tracks;
            total.notes += track.summary.notes;
            total.pitchBends += track.summary.pitchBends;
            total.controlChanges += track.summary.controlChanges;
            projected.push_back(std::move(track));
        }
        output.swap(projected);
        summary = total;
        return true;
    }
};

} // namespace hms::core
