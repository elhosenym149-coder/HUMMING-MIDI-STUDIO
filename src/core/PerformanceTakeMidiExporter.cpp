#include "core/PerformanceTakeMidiExporter.h"
#include "core/MidiExpressionProjector.h"
#include "core/MultiTrackMidiProjector.h"
#include <cmath>
#include <utility>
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
} // namespace hms::core
