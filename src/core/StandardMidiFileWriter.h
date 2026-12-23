#pragma once

#include "core/MultiTrackMidiProjector.h"

#include <cstdint>
#include <vector>

namespace hms::core {

struct StandardMidiFileOptions {
    double sampleRate{48000.0};
    double tempoBpm{120.0};
    std::uint16_t ticksPerQuarter{480};
};

struct StandardMidiFileSummary {
    std::uint16_t tracks{0}; // Includes the tempo/meta track.
    std::uint32_t notes{0};
    std::uint32_t pitchBends{0};
    std::uint32_t controlChanges{0};
    std::uint64_t durationTicks{0};
};

// Worker-thread Type-1 Standard MIDI File encoder. It never touches disk or
// the real-time audio callback; callers can write the returned bytes atomically.
class StandardMidiFileWriter {
public:
    static bool encode(const std::vector<TrackMidiProjection>& tracks,
                       const StandardMidiFileOptions& options,
                       std::vector<std::uint8_t>& output,
                       StandardMidiFileSummary& summary);
};

} // namespace hms::core
