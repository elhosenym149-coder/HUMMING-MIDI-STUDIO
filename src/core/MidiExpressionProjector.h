#pragma once

#include "core/PerformanceEventModel.h"
#include "core/InstrumentProfile.h"

#include <cstdint>
#include <vector>

namespace hms::core {

enum class MidiProjectionKind : std::uint8_t {
    NoteOn, NoteOff, PitchBend, ControlChange
};

struct MidiProjectionEvent {
    MidiProjectionKind kind{MidiProjectionKind::NoteOn};
    std::int64_t samplePosition{0};
    std::uint8_t channel{0};
    std::uint8_t data1{0};
    std::uint16_t data2{0};
    double confidence{0.0};
};

struct MidiProjectionConfig {
    std::uint8_t channel{0};
    std::uint8_t velocity{96};
    std::uint8_t pitchBendRangeSemitones{2};
    std::uint8_t expressionController{11};
    std::uint8_t vibratoController{1};
    double minimumConfidence{0.0};
};

struct MidiProjectionSummary {
    std::uint32_t notes{0};
    std::uint32_t pitchBends{0};
    std::uint32_t controlChanges{0};
};

// Offline/worker-thread projection. The returned event list is suitable for
// serialization to MIDI or transfer to a host-owned event queue; it allocates
// memory and must not be called from the audio callback.
class MidiExpressionProjector {
public:
    static bool project(const PerformanceTake& take,
                        std::vector<MidiProjectionEvent>& output,
                        MidiProjectionSummary& summary,
                        const MidiProjectionConfig& config = {});

    // Profile-aware worker projection: applies instrument range, octave
    // transposition, channel, bend range and controller capabilities.
    static bool project(const PerformanceTake& take,
                        const InstrumentProfile& instrument,
                        std::vector<MidiProjectionEvent>& output,
                        MidiProjectionSummary& summary,
                        double minimumConfidence = 0.0);
};

} // namespace hms::core
