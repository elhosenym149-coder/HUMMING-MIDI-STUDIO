#pragma once
#include "core/PreRecordSessionEngine.h"
#include "core/MultiInstrumentArrangementEngine.h"
#include "core/StandardMidiFileWriter.h"
#include <filesystem>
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
    // Encodes already-generated arrangement lanes as independent Type-1 tracks.
    // This API is intentionally separate from the first-release lead-only Take export.
    static bool encodeArrangement(const std::vector<ArrangementTrack>& arrangement,
                                  double sampleRate, double tempoBpm,
                                  std::vector<std::uint8_t>& output,
                                  StandardMidiFileSummary& summary,
                                  std::uint16_t ticksPerQuarter = 480,
                                  double minimumConfidence = 0.0);
    // Writes on a worker/UI thread, never from the VST3 audio callback.
    // The destination is replaced only after a complete temporary file exists.
    // Its parent directory must already exist; callers should obtain the path
    // from a save dialog or a user-configured export location.
    static bool writeFileAtomically(const std::filesystem::path& destination,
                                    const std::vector<std::uint8_t>& bytes);
};
} // namespace hms::core
