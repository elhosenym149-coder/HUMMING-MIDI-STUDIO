#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <array>
#include <cstddef>

namespace hms::vst3 {

class HmsProcessor final : public Steinberg::Vst::AudioEffect {
public:
    HmsProcessor();

    static Steinberg::FUnknown* createInstance(void*);

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
    Steinberg::uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;

private:
    static constexpr std::size_t kAnalysisFrameSize = 2048;
    static constexpr std::size_t kMaximumDecimation = 4;
    static constexpr std::size_t kFrameSize = kAnalysisFrameSize * kMaximumDecimation;
    static constexpr std::size_t kHopSize = 512;
    static constexpr double kMinimumFrequencyHz = 80.0;
    static constexpr double kMaximumFrequencyHz = 800.0;
    static constexpr double kYinThreshold = 0.15;
    static constexpr double kMaximumAcceptedCmnd = 0.35;
    static constexpr double kMinimumConfidence = 0.65;

    struct Pitch {
        bool voiced{false};
        double frequencyHz{0.0};
        double confidence{0.0};
        double rms{0.0};
    };

    void resetTracker() noexcept;
    void processFloat(const float* samples, Steinberg::int32 count, Steinberg::Vst::IEventList* events);
    void processDouble(const double* samples, Steinberg::int32 count, Steinberg::Vst::IEventList* events);
    void processSample(double sample, Steinberg::int32 sampleOffset, Steinberg::Vst::IEventList* events);
    Pitch estimatePitch() noexcept;
    void updateParameters(Steinberg::Vst::IParameterChanges* changes) noexcept;
    double interpretFrequency(double frequencyHz) const noexcept;
    void emitNoteOn(Steinberg::Vst::IEventList* events, Steinberg::int32 offset, int note);
    void emitNoteOff(Steinberg::Vst::IEventList* events, Steinberg::int32 offset);
    void emitPitchBend(Steinberg::Vst::IEventList* events, Steinberg::int32 offset, int note, double frequencyHz);
    void emitPitchBendCenter(Steinberg::Vst::IEventList* events, Steinberg::int32 offset);
    void emitPitchBendRange(Steinberg::Vst::IEventList* events, Steinberg::int32 offset);

    std::array<double, kFrameSize> ring_{};
    std::array<double, kAnalysisFrameSize> orderedFrame_{};
    std::array<double, kAnalysisFrameSize / 2 + 1> difference_{};
    std::array<double, kAnalysisFrameSize / 2 + 1> normalized_{};
    std::size_t writeIndex_{0};
    std::size_t samplesSinceAnalysis_{0};
    std::size_t samplesCollected_{0};
    double sampleRateHz_{44100.0};
    double minimumRms_{0.008};
    int maqamIndex_{0};
    int tonic_{0};
    int interpretationMode_{1};
    int pitchBendRangeSemitones_{2};
    int lastSentPitchBendRange_{0};
    bool bypass_{false};
    int activeNote_{-1};
    int unvoicedFrames_{0};
};

} // namespace hms::vst3
