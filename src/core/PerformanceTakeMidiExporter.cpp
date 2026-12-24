#include "core/PerformanceTakeMidiExporter.h"
#include "core/MidiExpressionProjector.h"
#include "core/MultiTrackMidiProjector.h"
#include <atomic>
#include <cmath>
#include <fstream>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cstdio>
#endif
namespace hms::core {
bool PerformanceTakeMidiExporter::encode(
    const PreRecordSessionResult& take, std::vector<std::uint8_t>& output,
    StandardMidiFileSummary& summary, std::uint16_t ticksPerQuarter,
    double minimumConfidence) {
    if (!take.refinedTake.isValid() || take.refinedTake.events.empty() ||
        !std::isfinite(take.config.tempoBpm) || take.config.tempoBpm < 20.0 ||
        take.config.tempoBpm > 300.0 || take.config.instruments.empty() ||
        !take.config.instruments.front().isValid() ||
        !std::isfinite(minimumConfidence) || minimumConfidence < 0.0 ||
        minimumConfidence > 1.0) return false;
    const auto& profile = take.config.instruments.front();
    TrackMidiProjection lead;
    lead.role = TrackRole::Lead;
    lead.instrumentId = profile.id;
    lead.instrumentName = profile.displayName;
    lead.channel = profile.midiChannel;
    lead.pitchBendRangeSemitones = profile.pitchBendRangeSemitones;
    if (!MidiExpressionProjector::project(take.refinedTake, profile,
            lead.events, lead.summary, minimumConfidence) || lead.events.empty())
        return false;
    StandardMidiFileOptions options;
    options.sampleRate = take.refinedTake.sampleRate;
    options.tempoBpm = take.config.tempoBpm;
    options.ticksPerQuarter = ticksPerQuarter;
    std::vector<std::uint8_t> encoded;
    StandardMidiFileSummary encodedSummary;
    if (!StandardMidiFileWriter::encode({lead}, options, encoded, encodedSummary))
        return false;
    output.swap(encoded);
    summary = encodedSummary;
    return true;
}


bool PerformanceTakeMidiExporter::encodeArrangement(
    const std::vector<ArrangementTrack>& arrangement, double sampleRate,
    double tempoBpm, std::vector<std::uint8_t>& output,
    StandardMidiFileSummary& summary, std::uint16_t ticksPerQuarter,
    double minimumConfidence) {
    if (arrangement.empty() || !std::isfinite(sampleRate) ||
        sampleRate < 8000.0 || sampleRate > 384000.0 ||
        !std::isfinite(tempoBpm) || tempoBpm < 20.0 || tempoBpm > 300.0 ||
        !std::isfinite(minimumConfidence) || minimumConfidence < 0.0 ||
        minimumConfidence > 1.0)
        return false;

    std::vector<TrackMidiProjection> projected;
    MultiTrackMidiProjectionSummary projectionSummary;
    if (!MultiTrackMidiProjector::project(arrangement, sampleRate, projected,
            projectionSummary, minimumConfidence) || projected.empty())
        return false;

    StandardMidiFileOptions options;
    options.sampleRate = sampleRate;
    options.tempoBpm = tempoBpm;
    options.ticksPerQuarter = ticksPerQuarter;
    std::vector<std::uint8_t> encoded;
    StandardMidiFileSummary encodedSummary;
    if (!StandardMidiFileWriter::encode(projected, options, encoded, encodedSummary))
        return false;

    output.swap(encoded);
    summary = encodedSummary;
    return true;
}

bool PerformanceTakeMidiExporter::writeFileAtomically(
    const std::filesystem::path& destination,
    const std::vector<std::uint8_t>& bytes) {
    if (destination.empty() || bytes.empty()) return false;
    static std::atomic<std::uint64_t> sequence{0};
    auto temporary = destination;
    temporary += ".hms-tmp-" + std::to_string(sequence.fetch_add(1, std::memory_order_relaxed));
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) return false;
        stream.write(reinterpret_cast<const char*>(bytes.data()),
                     static_cast<std::streamsize>(bytes.size()));
        stream.flush();
        if (!stream.good()) {
            stream.close();
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            return false;
        }
    }
#ifdef _WIN32
    const bool replaced = MoveFileExW(temporary.c_str(), destination.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    const bool replaced = std::rename(temporary.c_str(), destination.c_str()) == 0;
#endif
    if (!replaced) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
    }
    return replaced;
}
} // namespace hms::core
