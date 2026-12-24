#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace hms::core {

enum class EventKind : std::uint8_t {
    Note, Pitch, Onset, Dynamics, Articulation, PhraseBoundary, PercussionHit
};

enum class EventOrigin : std::uint8_t {
    Detected, Inferred, UserEdited, Imported
};

// Stable numeric values are serialized into PerformanceEvent::articulation.
// Never reorder existing values; append new articulation kinds at the end.
enum class ArticulationKind : std::uint16_t {
    None = 0,
    Vibrato = 1,
    Glide = 2,
    Trill = 3,
    Slide = 4,
    Staccato = 5,
    Legato = 6,
    Accent = 7,
    Tremolo = 8
};

struct PerformanceEvent {
    EventKind kind{EventKind::Note};
    EventOrigin origin{EventOrigin::Detected};
    std::int64_t samplePosition{0};
    double durationSamples{0.0};
    double pitchCents{0.0};
    // Uncorrected detected pitch is retained separately from interpreted pitch.
    double rawPitchCents{0.0};
    double value{0.0};
    double confidence{0.0};
    double rms{0.0}; // Pitch-frame RMS, separate from event value.
    std::uint8_t channel{0};
    std::uint8_t velocity{0};
    std::uint16_t articulation{0};

    [[nodiscard]] bool isValid() const noexcept {
        return samplePosition >= 0 &&
               std::isfinite(durationSamples) && durationSamples >= 0.0 &&
               std::isfinite(pitchCents) &&
               std::isfinite(rawPitchCents) &&
               std::isfinite(value) &&
               std::isfinite(confidence) && confidence >= 0.0 && confidence <= 1.0 &&
               std::isfinite(rms) && rms >= 0.0 &&
               channel <= 15 && velocity <= 127;
    }
};

struct PerformanceTake {
    std::string name;
    std::string source;
    std::string engineVersion;
    double sampleRate{44100.0};
    std::vector<PerformanceEvent> events;

    [[nodiscard]] bool isValid() const noexcept {
        if (!std::isfinite(sampleRate) || sampleRate < 8000.0 || sampleRate > 384000.0)
            return false;
        return std::all_of(events.begin(), events.end(),
                           [](const PerformanceEvent& event) { return event.isValid(); });
    }

    // Stable ordering preserves capture order for simultaneous events.
    bool normalize() {
        if (!isValid()) return false;
        std::stable_sort(events.begin(), events.end(),
                         [](const PerformanceEvent& a, const PerformanceEvent& b) {
                             return a.samplePosition < b.samplePosition;
                         });
        return true;
    }

    bool append(const PerformanceEvent& event) {
        if (!event.isValid()) return false;
        events.push_back(event);
        return true;
    }

    void clear() noexcept { events.clear(); }
};

} // namespace hms::core
