#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "dsp/PitchTracker.h"
#include "dsp/PercussionOnsetDetector.h"
#include "core/InstrumentProfileCatalog.h"
#include "bridge/VirtualMidiWorker.h"
#include "core/PerformanceCaptureWorker.h"
#include "core/PerformanceTakeMidiExportWorker.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "pluginterfaces/base/ibstream.h"

#include <array>
#include <filesystem>
#include <vector>

namespace hms::vst3 {

class HmsProcessor final : public Steinberg::Vst::AudioEffect {
public:
    HmsProcessor();
    ~HmsProcessor() SMTG_OVERRIDE;

    static Steinberg::FUnknown* createInstance(void*);

    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API notify(Steinberg::Vst::IMessage* message) SMTG_OVERRIDE;
    [[nodiscard]] const hms::core::PreRecordSessionResult& lastCaptureResult() const noexcept { return lastCaptureResult_; }
    [[nodiscard]] std::vector<hms::core::PreRecordSessionResult> capturedTakesSnapshot() const {
        return captureWorker_.snapshotCompletedTakes();
    }
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) SMTG_OVERRIDE;
    Steinberg::uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;

private:
    static constexpr double kMinimumConfidence = 0.65;
    static constexpr int kTargetInstrumentOptionCount = 44;
    static constexpr int kInputModeOptionCount = 6;

    static int profileIndexForTarget(int targetInstrument) noexcept;
    const hms::core::InstrumentProfile* activeInstrumentProfile() const noexcept;

    void resetTracker() noexcept;
    void publishVirtualMidiStatus(Steinberg::Vst::IParameterChanges* changes) noexcept;
    void queueVirtualMidi(hms::core::MidiProjectionKind kind, int channel, int data1, int data2) noexcept;
    void closeActiveNote(Steinberg::Vst::IEventList* events, Steinberg::int32 offset) noexcept;
    void processFloat(const float* samples, Steinberg::int32 count, Steinberg::Vst::IEventList* events, Steinberg::Vst::IParameterChanges* changes);
    void processDouble(const double* samples, Steinberg::int32 count, Steinberg::Vst::IEventList* events, Steinberg::Vst::IParameterChanges* changes);
    void processSample(double sample, Steinberg::int32 sampleOffset, Steinberg::Vst::IEventList* events);
    void updateParametersAtOffset(Steinberg::Vst::IParameterChanges* changes, Steinberg::int32 offset, Steinberg::Vst::IEventList* events) noexcept;
    void emitNoteOn(Steinberg::Vst::IEventList* events, Steinberg::int32 offset, int note, int velocityOverride = -1);
    void emitNoteOff(Steinberg::Vst::IEventList* events, Steinberg::int32 offset);
    void emitPitchBend(Steinberg::Vst::IEventList* events, Steinberg::int32 offset, int note, double frequencyHz);
    void emitPitchBendCenter(Steinberg::Vst::IEventList* events, Steinberg::int32 offset);
    void emitPitchBendRange(Steinberg::Vst::IEventList* events, Steinberg::int32 offset);

    hms::bridge::VirtualMidiWorker virtualMidiWorker_{};
    hms::core::PerformanceCaptureWorker captureWorker_{};
    hms::core::PerformanceTakeMidiExportWorker midiExportWorker_{};
    hms::core::PreRecordSessionResult lastCaptureResult_{};
    std::int64_t absoluteSamplePosition_{0};
    std::int64_t currentBlockStartSamplePosition_{0};
    hms::dsp::PitchTracker pitchTracker_{};
    hms::dsp::PercussionOnsetDetector percussionDetector_{};
    double sampleRateHz_{44100.0};
    double manualTempoBpm_{120.0};
    double activeTempoBpm_{120.0};
    bool hostTempoSync_{false};
    int percussionNoteSamplesRemaining_{0};
    std::vector<hms::core::InstrumentProfile> instrumentProfiles_{};
    double minimumRms_{0.008};
    int maqamIndex_{0};
    int tonic_{0};
    int interpretationMode_{1};
    int pitchBendRangeSemitones_{2};
    int midiChannel_{0};
    int midiVelocity_{80};
    int targetInstrument_{0};
    int inputMode_{0};
    int activeInstrumentProfileIndex_{-1};
    int lastSentPitchBendRange_{0};
    bool bypass_{false};
    bool virtualMidiEnabled_{false};
    bool captureEnabled_{false};
    int lastReportedVirtualMidiStatus_{-1};
    bool activeNotePitchBend_{false};
    int activeNote_{-1};
    int activeNoteChannel_{0};
    int candidateNote_{-1};
    int candidateNoteFrames_{0};
    int noteStabilityFrames_{2};
    int unvoicedFrames_{0};
    std::array<Steinberg::int32, 128> parameterPointCursors_{};
};

} // namespace hms::vst3
