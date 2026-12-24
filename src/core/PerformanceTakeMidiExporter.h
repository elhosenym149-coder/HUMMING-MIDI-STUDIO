#pragma once
#include "core/PreRecordSessionEngine.h"
#include "core/StandardMidiFileWriter.h"
namespace hms::core {
// Offline export of a completed captured take. This first version exports
// the captured lead only and never fabricates accompaniment lanes.
class PerformanceTakeMidiExporter {
public:
    static bool encode(const PreRecordSessionResult& take,
                       std::vector<std::uint8_t>& output,
                       StandardMidiFileSummary& summary,
                       std::uint16_t ticksPerQuarter = 480,
                       double minimumConfidence = 0.0);
};
} // namespace hms::core
