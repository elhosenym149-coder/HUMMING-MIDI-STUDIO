#include "core/PreRecordSessionEngine.h"

#include <cmath>
#include <utility>

namespace hms::core {

const char* PreRecordSessionEngine::sourceName(CaptureSource source) noexcept {
    switch (source) {
    case CaptureSource::DirectMicrophone: return "Direct microphone";
    case CaptureSource::DawAudioTrack: return "DAW audio track";
    case CaptureSource::ImportedAudio: return "Imported audio";
    }
    return "Unknown";
}

bool PreRecordSessionEngine::prepare(const PreRecordSessionConfig& config,
                                     double sampleRate, std::string takeName) {
    if (state_ == PreRecordSessionState::Recording || !config.isValid() ||
        !std::isfinite(sampleRate) || sampleRate < 8000.0 || sampleRate > 384000.0)
        return false;

    config_ = config;
    take_ = {};
    take_.name = takeName.empty() ? "HMS Take" : std::move(takeName);
    take_.source = sourceName(config.captureSource);
    take_.engineVersion = "HMS-PreRecord-1";
    take_.sampleRate = sampleRate;
    startSamplePosition_ = 0;
    state_ = PreRecordSessionState::Ready;
    return true;
}

bool PreRecordSessionEngine::start(std::int64_t startSamplePosition) {
    if (state_ != PreRecordSessionState::Ready || startSamplePosition < 0)
        return false;
    startSamplePosition_ = startSamplePosition;
    state_ = PreRecordSessionState::Recording;
    return true;
}

bool PreRecordSessionEngine::append(const PerformanceEvent& event) {
    if (state_ != PreRecordSessionState::Recording ||
        event.samplePosition < startSamplePosition_)
        return false;
    return take_.append(event);
}

bool PreRecordSessionEngine::setTempoBpm(double tempoBpm) noexcept {
    if (state_ != PreRecordSessionState::Recording || !std::isfinite(tempoBpm) ||
        tempoBpm < 20.0 || tempoBpm > 300.0) return false;
    config_.tempoBpm = tempoBpm;
    config_.quantize.tempoBpm = tempoBpm;
    return true;
}

bool PreRecordSessionEngine::finish(PreRecordSessionResult& result) {
    if (state_ != PreRecordSessionState::Recording) return false;

    PerformanceTake raw = take_;
    if (!raw.normalize()) return false;

    PerformanceTake refined;
    PerformanceQuantizeSummary localSummary{};
    if (!PerformanceQuantizer::apply(raw, config_.quantize, refined, localSummary))
        return false;

    PreRecordSessionResult completed;
    completed.config = config_;
    completed.rawTake = raw;
    completed.refinedTake = std::move(refined);
    completed.quantizeSummary = localSummary;
    result = std::move(completed);
    take_ = std::move(raw);
    state_ = PreRecordSessionState::Completed;
    return true;
}

bool PreRecordSessionEngine::cancel() {
    if (state_ != PreRecordSessionState::Recording) return false;
    take_.events.clear();
    state_ = PreRecordSessionState::Ready;
    startSamplePosition_ = 0;
    return true;
}

void PreRecordSessionEngine::reset() noexcept {
    take_ = {};
    config_ = {};
    startSamplePosition_ = 0;
    state_ = PreRecordSessionState::Empty;
}

} // namespace hms::core
