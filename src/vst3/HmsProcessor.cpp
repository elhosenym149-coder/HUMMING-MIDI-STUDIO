#include "HmsProcessor.h"
#include "HmsIds.h"
#include "dsp/MaqamInterpreter.h"
#include "core/InstrumentProfileCatalog.h"
#include "core/PreRecordSessionConfig.h"
#include "core/PerformanceEventModel.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <utility>

namespace hms::vst3 {
namespace {
double midiFrequency(int note) noexcept {
    return 440.0 * std::pow(2.0, (static_cast<double>(note) - 69.0) / 12.0);
}

double parabolicOffset(double left, double center, double right) noexcept {
    const double denominator = left - 2.0 * center + right;
    if (std::abs(denominator) < 1.0e-12) {
        return 0.0;
    }
    return std::clamp(0.5 * (left - right) / denominator, -1.0, 1.0);
}
} // namespace

HmsProcessor::HmsProcessor()
    : instrumentProfiles_(hms::core::InstrumentProfileCatalog::builtIn()) {
    setControllerClass(kHmsControllerUID);
}
HmsProcessor::~HmsProcessor() {
    virtualMidiWorker_.stop();
    hms::core::PreRecordSessionResult ignored;
    (void)captureWorker_.stop(ignored);
}

int HmsProcessor::profileIndexForTarget(int targetInstrument) noexcept {
    // The 42 catalog entries are ordered exactly like menu choices 2..43.
    return targetInstrument >= 2 && targetInstrument < kTargetInstrumentOptionCount
        ? targetInstrument - 2 : -1;
}

const hms::core::InstrumentProfile* HmsProcessor::activeInstrumentProfile() const noexcept {
    if (activeInstrumentProfileIndex_ < 0 ||
        static_cast<std::size_t>(activeInstrumentProfileIndex_) >= instrumentProfiles_.size())
        return nullptr;
    return &instrumentProfiles_[static_cast<std::size_t>(activeInstrumentProfileIndex_)];
}

Steinberg::FUnknown* HmsProcessor::createInstance(void*) {
    return static_cast<Steinberg::Vst::IAudioProcessor*>(new HmsProcessor());
}

Steinberg::tresult PLUGIN_API HmsProcessor::initialize(Steinberg::FUnknown* context) {
    const auto result = AudioEffect::initialize(context);
    if (result != Steinberg::kResultOk) {
        return result;
    }
    addAudioInput(STR16("Voice Input"), Steinberg::Vst::SpeakerArr::kMono);
    addAudioOutput(STR16("Voice Thru"), Steinberg::Vst::SpeakerArr::kMono);
    addEventOutput(STR16("MIDI Output"), 16);
    return Steinberg::kResultOk;
}

Steinberg::tresult PLUGIN_API HmsProcessor::setupProcessing(Steinberg::Vst::ProcessSetup& setup) {
    const auto result = AudioEffect::setupProcessing(setup);
    if (result == Steinberg::kResultOk && setup.sampleRate > 0.0) {
        sampleRateHz_ = setup.sampleRate;
        pitchTracker_.setSampleRate(setup.sampleRate);
        percussionDetector_.setSampleRate(setup.sampleRate);
        resetTracker();
    }
    return result;
}


Steinberg::tresult PLUGIN_API HmsProcessor::notify(Steinberg::Vst::IMessage* message) {
    if (message == nullptr || message->getMessageID() == nullptr)
        return Steinberg::kInvalidArgument;
    const char* id = message->getMessageID();
    auto* attributes = message->getAttributes();
    if (attributes == nullptr) return Steinberg::kResultFalse;

    auto sendStatus = [this](hms::core::MidiExportSnapshot snapshot) {
        auto* reply = allocateMessage();
        if (reply == nullptr) return;
        reply->setMessageID("HMS_EXPORT_STATUS");
        if (auto* data = reply->getAttributes()) {
            (void)data->setInt("state", static_cast<Steinberg::int64>(snapshot.state));
            (void)data->setInt("error", static_cast<Steinberg::int64>(snapshot.error));
            (void)data->setInt("notes", static_cast<Steinberg::int64>(snapshot.summary.notes));
            (void)data->setInt("tracks", static_cast<Steinberg::int64>(snapshot.summary.tracks));
        }
        (void)sendMessage(reply);
        reply->release();
    };

    if (std::strcmp(id, "HMS_TAKE_LIST_REQUEST") == 0) {
        // This is a VST connection-point/UI-thread callback, not the audio thread.
        const auto takes = capturedTakesSnapshot();
        auto* reply = allocateMessage();
        if (reply == nullptr) return Steinberg::kResultFalse;
        reply->setMessageID("HMS_TAKE_LIST");
        if (auto* data = reply->getAttributes()) {
            (void)data->setInt("count", static_cast<Steinberg::int64>(takes.size()));
            static constexpr const char* maqamNames[] = {
                "Rast", "Bayati", "Hijaz", "Nahawand",
                "Saba", "Sikah", "Kurd", "Ajam"
            };
            static constexpr const char* tonicNames[] = {
                "C", "C#", "D", "D#", "E", "F",
                "F#", "G", "G#", "A", "A#", "B"
            };
            for (std::size_t i = 0; i < takes.size(); ++i) {
                const auto& take = takes[i];
                const auto& name = take.refinedTake.name;
                const std::string fallback = "HMS Take " + std::to_string(i + 1);
                const auto& safeName = name.empty() ? fallback : name;
                const auto maqam = (take.config.maqamIndex >= 0 && take.config.maqamIndex < 8)
                    ? maqamNames[take.config.maqamIndex] : "Unknown maqam";
                const auto tonic = (take.config.tonic >= 0 && take.config.tonic < 12)
                    ? tonicNames[take.config.tonic] : "?";
                const auto instrument = take.config.instruments.empty()
                    ? std::string("Unassigned")
                    : take.config.instruments.front().displayName;
                const auto tempo = static_cast<int>(std::lround(take.config.tempoBpm));
                const std::string label = safeName + " | " + std::to_string(tempo) +
                    " BPM | " + maqam + " " + tonic + " | " + instrument;
                const auto key = "take" + std::to_string(i);
                const auto fileKey = "takeFileName" + std::to_string(i);
                (void)data->setBinary(key.c_str(), label.data(),
                    static_cast<Steinberg::uint32>(label.size()));
                (void)data->setBinary(fileKey.c_str(), safeName.data(),
                    static_cast<Steinberg::uint32>(safeName.size()));
            }
        }
        (void)sendMessage(reply);
        reply->release();
        return Steinberg::kResultOk;
    }

    if (std::strcmp(id, "HMS_EXPORT_REQUEST") == 0) {
        Steinberg::int64 selected = -1;
        const void* pathBytes = nullptr;
        Steinberg::uint32 pathSize = 0;
        if (attributes->getInt("take", selected) != Steinberg::kResultTrue ||
            selected < 0 ||
            attributes->getBinary("path", pathBytes, pathSize) != Steinberg::kResultTrue ||
            pathBytes == nullptr || pathSize == 0) {
            sendStatus({hms::core::MidiExportState::Failed,
                        hms::core::MidiExportError::InvalidRequest, {}});
            return Steinberg::kInvalidArgument;
        }
        auto takes = capturedTakesSnapshot();
        if (static_cast<std::size_t>(selected) >= takes.size()) {
            sendStatus({hms::core::MidiExportState::Failed,
                        hms::core::MidiExportError::InvalidRequest, {}});
            return Steinberg::kInvalidArgument;
        }
        const auto* begin = static_cast<const char*>(pathBytes);
        const auto destination = std::filesystem::u8path(begin, begin + pathSize);
        const bool started = midiExportWorker_.start(
            std::move(takes[static_cast<std::size_t>(selected)]), destination);
        sendStatus(started ? midiExportWorker_.poll()
                           : hms::core::MidiExportSnapshot{
                               hms::core::MidiExportState::Failed,
                               hms::core::MidiExportError::WorkerException, {}});
        return started ? Steinberg::kResultOk : Steinberg::kResultFalse;
    }

    if (std::strcmp(id, "HMS_EXPORT_STATUS_REQUEST") == 0) {
        sendStatus(midiExportWorker_.poll());
        return Steinberg::kResultOk;
    }
    return Steinberg::kResultFalse;
}

Steinberg::tresult PLUGIN_API HmsProcessor::setActive(Steinberg::TBool state) {
    resetTracker();
    lastReportedVirtualMidiStatus_ = -1;
    const auto result = AudioEffect::setActive(state);
    if (result != Steinberg::kResultOk) return result;
    if (state) {
        absoluteSamplePosition_ = 0;
        currentBlockStartSamplePosition_ = 0;
        captureEnabled_ = false;
        virtualMidiWorker_.start(L"HMS Virtual MIDI");
        virtualMidiWorker_.setEnabled(virtualMidiEnabled_);

        hms::core::PreRecordSessionConfig config{};
        config.tempoBpm = manualTempoBpm_;
        config.quantize.tempoBpm = config.tempoBpm;
        config.syncToHostTempo = hostTempoSync_;
        activeTempoBpm_ = config.tempoBpm;
        config.maqamIndex = maqamIndex_;
        config.tonic = tonic_;
        config.correctionMode = static_cast<hms::core::PitchCorrectionMode>(interpretationMode_);
        switch (inputMode_) {
        case 1: config.performanceSource = hms::core::PerformanceSource::Humming; break;
        case 2: config.performanceSource = hms::core::PerformanceSource::Singing; break;
        case 3: config.performanceSource = hms::core::PerformanceSource::InstrumentSolo; break;
        case 4: config.performanceSource = hms::core::PerformanceSource::Percussion; break;
        case 5: config.performanceSource = hms::core::PerformanceSource::RecordedAudio; break;
        default: config.performanceSource = hms::core::PerformanceSource::Singing; break;
        }
        hms::core::InstrumentProfile profile{};
        if (const auto* selected = activeInstrumentProfile()) {
            profile = *selected;
        } else {
            profile.id = "hms-capture";
            profile.displayName = "HMS Capture";
            profile.lowestMidiNote = 0;
            profile.highestMidiNote = 127;
        }
        profile.midiChannel = static_cast<std::uint8_t>(midiChannel_);
        config.instruments.push_back(std::move(profile));
        const int captureSource = inputMode_ == 1 ? 0 : inputMode_ == 3 ? 2 :
            inputMode_ == 4 ? 3 : inputMode_ == 5 ? 4 : 1;
        captureWorker_.setNextTakeOptions(maqamIndex_, tonic_, interpretationMode_,
            captureSource, targetInstrument_, midiChannel_);
        (void)captureWorker_.start(config, sampleRateHz_, "HMS Live Take", false);
    } else {
        captureEnabled_ = false;
        virtualMidiWorker_.stop();
        hms::core::PreRecordSessionResult completed;
        if (captureWorker_.stop(completed)) lastCaptureResult_ = std::move(completed);
    }
    return result;
}

Steinberg::tresult PLUGIN_API HmsProcessor::canProcessSampleSize(Steinberg::int32 symbolicSampleSize) {
    return (symbolicSampleSize == Steinberg::Vst::kSample32 ||
            symbolicSampleSize == Steinberg::Vst::kSample64)
        ? Steinberg::kResultTrue : Steinberg::kResultFalse;
}

Steinberg::uint32 PLUGIN_API HmsProcessor::getLatencySamples() {
    const auto analysisLatency = pitchTracker_.latencySamples();
    const auto hopLatency = analysisLatency / 4;
    return static_cast<Steinberg::uint32>(
        analysisLatency + hopLatency * static_cast<std::size_t>(noteStabilityFrames_ - 1));
}


Steinberg::tresult PLUGIN_API HmsProcessor::getState(Steinberg::IBStream* state) {
    if (state == nullptr) return Steinberg::kInvalidArgument;
    Steinberg::int32 magic = 0x484D5031; // HMP1
    Steinberg::int32 version = 5;
    Steinberg::int32 values[] = {
        maqamIndex_, tonic_, interpretationMode_, pitchBendRangeSemitones_,
        midiChannel_, midiVelocity_, noteStabilityFrames_, bypass_ ? 1 : 0,
        targetInstrument_, inputMode_, virtualMidiEnabled_ ? 1 : 0
    };
    Steinberg::int32 written = 0;
    if (state->write(&magic, sizeof(magic), &written) != Steinberg::kResultOk ||
        written != sizeof(magic)) return Steinberg::kResultFalse;
    if (state->write(&version, sizeof(version), &written) != Steinberg::kResultOk ||
        written != sizeof(version)) return Steinberg::kResultFalse;
    for (auto& value : values) {
        if (state->write(&value, sizeof(value), &written) != Steinberg::kResultOk ||
            written != sizeof(value)) return Steinberg::kResultFalse;
    }
    double gate = minimumRms_;
    if (state->write(&gate, sizeof(gate), &written) != Steinberg::kResultOk ||
        written != sizeof(gate)) return Steinberg::kResultFalse;
    Steinberg::int32 sync = hostTempoSync_ ? 1 : 0;
    if (state->write(&manualTempoBpm_, sizeof(manualTempoBpm_), &written) != Steinberg::kResultOk ||
        written != sizeof(manualTempoBpm_) ||
        state->write(&sync, sizeof(sync), &written) != Steinberg::kResultOk ||
        written != sizeof(sync)) return Steinberg::kResultFalse;
    return Steinberg::kResultOk;
}

Steinberg::tresult PLUGIN_API HmsProcessor::setState(Steinberg::IBStream* state) {
    if (state == nullptr) return Steinberg::kInvalidArgument;
    Steinberg::int32 magic = 0;
    Steinberg::int32 version = 0;
    Steinberg::int32 values[11]{};
    Steinberg::int32 read = 0;
    if (state->read(&magic, sizeof(magic), &read) != Steinberg::kResultOk ||
        read != sizeof(magic) || magic != 0x484D5031) return Steinberg::kResultFalse;
    if (state->read(&version, sizeof(version), &read) != Steinberg::kResultOk ||
        read != sizeof(version) || (version < 1 || version > 5)) return Steinberg::kResultFalse;
    const Steinberg::int32 valueCount = version == 1 ? 8 : (version == 2 ? 9 : (version == 3 ? 10 : 11));
    for (Steinberg::int32 i = 0; i < valueCount; ++i) {
        auto& value = values[i];
        if (state->read(&value, sizeof(value), &read) != Steinberg::kResultOk ||
            read != sizeof(value)) return Steinberg::kResultFalse;
    }
    double gate = 0.0;
    if (state->read(&gate, sizeof(gate), &read) != Steinberg::kResultOk ||
        read != sizeof(gate) || !std::isfinite(gate) || gate < 0.0 || gate > 1.0) {
        return Steinberg::kResultFalse;
    }
    double manualTempo = 120.0;
    Steinberg::int32 hostSync = 0;
    if (version >= 5 &&
        (state->read(&manualTempo, sizeof(manualTempo), &read) != Steinberg::kResultOk ||
         read != sizeof(manualTempo) || !std::isfinite(manualTempo) ||
         manualTempo < 20.0 || manualTempo > 300.0 ||
         state->read(&hostSync, sizeof(hostSync), &read) != Steinberg::kResultOk ||
         read != sizeof(hostSync) || hostSync < 0 || hostSync > 1))
        return Steinberg::kResultFalse;
    if (values[0] < 0 || values[0] > 7 || values[1] < 0 || values[1] > 11 ||
        values[2] < 0 || values[2] > 2 || values[3] < 1 || values[3] > 12 ||
        values[4] < 0 || values[4] > 15 || values[5] < 1 || values[5] > 127 ||
        values[6] < 1 || values[6] > 5 || values[7] < 0 || values[7] > 1 ||
        (version >= 2 && (values[8] < 0 || values[8] >= kTargetInstrumentOptionCount)) ||
        (version >= 3 && (values[9] < 0 || values[9] >= kInputModeOptionCount)) ||
        (version >= 4 && (values[10] < 0 || values[10] > 1))) {
        return Steinberg::kResultFalse;
    }
    maqamIndex_ = values[0];
    tonic_ = values[1];
    interpretationMode_ = values[2];
    pitchBendRangeSemitones_ = values[3];
    midiChannel_ = values[4];
    midiVelocity_ = values[5];
    noteStabilityFrames_ = values[6];
    bypass_ = values[7] != 0;
    targetInstrument_ = version >= 2 ? values[8] : 0;
    inputMode_ = version >= 3 ? values[9] : 0;
    virtualMidiEnabled_ = version >= 4 && values[10] != 0;
    manualTempoBpm_ = manualTempo;
    activeTempoBpm_ = manualTempo;
    hostTempoSync_ = hostSync != 0;
    virtualMidiWorker_.setEnabled(virtualMidiEnabled_);
    activeInstrumentProfileIndex_ = profileIndexForTarget(targetInstrument_);
    switch (inputMode_) {
    case 1: pitchTracker_.setFrequencyRange(70.0, 650.0); break; // humming
    case 2: pitchTracker_.setFrequencyRange(65.0, 1100.0); break; // singing
    case 3: pitchTracker_.setFrequencyRange(50.0, 1500.0); break; // instrument imitation
    case 5: pitchTracker_.setFrequencyRange(50.0, 1500.0); break; // recorded pitched source
    default: pitchTracker_.setFrequencyRange(80.0, 800.0); break; // auto / percussion placeholder
    }
    minimumRms_ = gate;
    resetTracker();
    return Steinberg::kResultOk;
}

void HmsProcessor::closeActiveNote(Steinberg::Vst::IEventList* events,
                                     Steinberg::int32 offset) noexcept {
    if (activeNote_ >= 0) {
        emitNoteOff(events, offset);
        if (activeNotePitchBend_) emitPitchBendCenter(events, offset);
        activeNote_ = -1;
        activeNotePitchBend_ = false;
    }
}

void HmsProcessor::resetTracker() noexcept {
    pitchTracker_.reset();
    percussionDetector_.reset();
    percussionNoteSamplesRemaining_ = 0;
    activeNote_ = -1;
    activeNotePitchBend_ = false;
    activeNoteChannel_ = midiChannel_;
    candidateNote_ = -1;
    candidateNoteFrames_ = 0;
    unvoicedFrames_ = 0;
    lastSentPitchBendRange_ = 0;
}

Steinberg::tresult PLUGIN_API HmsProcessor::process(Steinberg::Vst::ProcessData& data) {
    auto* events = data.outputEvents;
    currentBlockStartSamplePosition_ = absoluteSamplePosition_;
    if (data.numSamples > 0) absoluteSamplePosition_ += data.numSamples;
    double tempoForBlock = manualTempoBpm_;
    if (hostTempoSync_ && data.processContext != nullptr &&
        (data.processContext->state & Steinberg::Vst::ProcessContext::kTempoValid) != 0 &&
        std::isfinite(data.processContext->tempo) &&
        data.processContext->tempo >= 20.0 && data.processContext->tempo <= 300.0)
        tempoForBlock = data.processContext->tempo;
    if (tempoForBlock != activeTempoBpm_) {
        activeTempoBpm_ = tempoForBlock;
        (void)captureWorker_.setTempoBpm(activeTempoBpm_);
    }
    publishVirtualMidiStatus(data.outputParameterChanges);
    // A channel change must terminate the previous note on its original channel.
    // Otherwise a held note can remain stuck in the destination instrument while
    // subsequent events are sent to the newly selected channel.
    parameterPointCursors_.fill(0);
    if (bypass_) {
        closeActiveNote(events, 0);
        resetTracker();
    }
    const auto* selectedProfile = activeInstrumentProfile();
    const bool supportsPitchBend = selectedProfile == nullptr || selectedProfile->supportsPitchBend;
    if (!bypass_ && inputMode_ != 4 && supportsPitchBend &&
        lastSentPitchBendRange_ != pitchBendRangeSemitones_) {
        emitPitchBendRange(events, 0);
        lastSentPitchBendRange_ = pitchBendRangeSemitones_;
    }
    if (data.numSamples <= 0) return Steinberg::kResultOk;
    const auto clearAudioOutput = [&data]() {
        if (data.numOutputs < 1 || data.outputs == nullptr ||
            data.outputs[0].numChannels < 1) return;
        if (data.symbolicSampleSize == Steinberg::Vst::kSample32) {
            auto* output = data.outputs[0].channelBuffers32[0];
            if (output != nullptr) std::fill_n(output, data.numSamples, 0.0f);
        } else if (data.symbolicSampleSize == Steinberg::Vst::kSample64) {
            auto* output = data.outputs[0].channelBuffers64[0];
            if (output != nullptr) std::fill_n(output, data.numSamples, 0.0);
        }
    };
    if (data.numInputs < 1 || data.inputs == nullptr ||
        data.inputs[0].numChannels < 1) {
        closeActiveNote(events, 0);
        resetTracker();
        clearAudioOutput();
        return Steinberg::kResultOk;
    }
    if (data.symbolicSampleSize == Steinberg::Vst::kSample32) {
        const auto* samples = data.inputs[0].channelBuffers32[0];
        if (samples != nullptr) {
            processFloat(samples, data.numSamples, events, data.inputParameterChanges);
            if (data.numOutputs > 0 && data.outputs != nullptr &&
                data.outputs[0].numChannels > 0 &&
                data.outputs[0].channelBuffers32[0] != nullptr) {
                std::memmove(data.outputs[0].channelBuffers32[0], samples,
                             static_cast<std::size_t>(data.numSamples) * sizeof(float));
            }
        } else {
            closeActiveNote(events, 0);
            resetTracker();
            clearAudioOutput();
        }
    } else if (data.symbolicSampleSize == Steinberg::Vst::kSample64) {
        const auto* samples = data.inputs[0].channelBuffers64[0];
        if (samples != nullptr) {
            processDouble(samples, data.numSamples, events, data.inputParameterChanges);
            if (data.numOutputs > 0 && data.outputs != nullptr &&
                data.outputs[0].numChannels > 0 &&
                data.outputs[0].channelBuffers64[0] != nullptr) {
                std::memmove(data.outputs[0].channelBuffers64[0], samples,
                             static_cast<std::size_t>(data.numSamples) * sizeof(double));
            }
        } else {
            closeActiveNote(events, 0);
            resetTracker();
            clearAudioOutput();
        }
    }
    return Steinberg::kResultOk;
}

void HmsProcessor::publishVirtualMidiStatus(
    Steinberg::Vst::IParameterChanges* changes) noexcept {
    if (changes == nullptr) return;
    const int status = !virtualMidiEnabled_ ? 0 : (virtualMidiWorker_.isConnected() ? 2 : 1);
    if (status == lastReportedVirtualMidiStatus_) return;
    Steinberg::int32 queueIndex = 0;
    auto* queue = changes->addParameterData(kVirtualMidiStatusParameter, queueIndex);
    if (queue == nullptr) return;
    Steinberg::int32 pointIndex = 0;
    const auto normalized = static_cast<Steinberg::Vst::ParamValue>(status) / 2.0;
    if (queue->addPoint(0, normalized, pointIndex) == Steinberg::kResultTrue)
        lastReportedVirtualMidiStatus_ = status;
}

void HmsProcessor::processFloat(const float* samples, Steinberg::int32 count,
                                Steinberg::Vst::IEventList* events,
                                Steinberg::Vst::IParameterChanges* changes) {
    for (Steinberg::int32 i = 0; i < count; ++i) {
        updateParametersAtOffset(changes, i, events);
        if (!bypass_) processSample(static_cast<double>(samples[i]), i, events);
    }
}

void HmsProcessor::processDouble(const double* samples, Steinberg::int32 count,
                                 Steinberg::Vst::IEventList* events,
                                 Steinberg::Vst::IParameterChanges* changes) {
    for (Steinberg::int32 i = 0; i < count; ++i) {
        updateParametersAtOffset(changes, i, events);
        if (!bypass_) processSample(samples[i], i, events);
    }
}

void HmsProcessor::processSample(double sample, Steinberg::int32 sampleOffset,
                                 Steinberg::Vst::IEventList* events) {
    if (inputMode_ == 4) {
        if (percussionNoteSamplesRemaining_ > 0 && --percussionNoteSamplesRemaining_ == 0)
            closeActiveNote(events, sampleOffset);
        hms::dsp::PercussionHit hit{};
        if (percussionDetector_.pushSample(sample, hit)) {
            if (activeNote_ >= 0) closeActiveNote(events, sampleOffset);
            activeNote_ = hit.midiNote;
            activeNotePitchBend_ = false;
            activeNoteChannel_ = midiChannel_;
            emitNoteOn(events, sampleOffset, activeNote_, hit.velocity);
            if (captureEnabled_) {
                hms::core::PerformanceEvent event{};
                event.kind = hms::core::EventKind::PercussionHit;
                event.samplePosition = currentBlockStartSamplePosition_ + sampleOffset;
                event.pitchCents = static_cast<double>(hit.midiNote) * 100.0;
                event.rawPitchCents = event.pitchCents;
                event.value = static_cast<double>(hit.velocity) / 127.0;
                event.confidence = 1.0;
                event.velocity = static_cast<std::uint8_t>(hit.velocity);
                event.channel = static_cast<std::uint8_t>(midiChannel_);
                (void)captureWorker_.enqueue(event);
            }
            percussionNoteSamplesRemaining_ = std::max(1, static_cast<int>(sampleRateHz_ * 0.06));
        }
        return;
    }
    hms::dsp::PitchEstimate pitch{};
    if (!pitchTracker_.pushSample(sample, minimumRms_, pitch)) return;

    if (!pitch.voiced || pitch.confidence < kMinimumConfidence) {
        if (captureEnabled_) {
            hms::core::PerformanceEvent event{};
            event.kind = hms::core::EventKind::Pitch;
            event.samplePosition = currentBlockStartSamplePosition_ + sampleOffset;
            event.confidence = 0.0;
            event.rms = pitch.rms;
            event.channel = static_cast<std::uint8_t>(midiChannel_);
            event.velocity = static_cast<std::uint8_t>(midiVelocity_);
            (void)captureWorker_.enqueue(event);
        }
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
        if (++unvoicedFrames_ >= 2 && activeNote_ >= 0) {
            emitNoteOff(events, sampleOffset);
            if (activeNotePitchBend_) emitPitchBendCenter(events, sampleOffset);
            activeNote_ = -1;
            activeNotePitchBend_ = false;
        }
        return;
    }

    unvoicedFrames_ = 0;
    const double interpretedFrequency = hms::dsp::MaqamInterpreter::apply(
        pitch.frequencyHz, maqamIndex_, tonic_,
        static_cast<hms::dsp::InterpretationMode>(interpretationMode_));
    if (captureEnabled_) {
        hms::core::PerformanceEvent event{};
        event.kind = hms::core::EventKind::Pitch;
        event.samplePosition = currentBlockStartSamplePosition_ + sampleOffset;
        event.rawPitchCents = 6900.0 + 1200.0 * std::log2(pitch.frequencyHz / 440.0);
        event.pitchCents = 6900.0 + 1200.0 * std::log2(interpretedFrequency / 440.0);
        event.confidence = pitch.confidence;
        event.rms = pitch.rms;
        event.channel = static_cast<std::uint8_t>(midiChannel_);
        event.velocity = static_cast<std::uint8_t>(midiVelocity_);
        (void)captureWorker_.enqueue(event);
    }
    int note = static_cast<int>(std::lround(
        69.0 + 12.0 * std::log2(interpretedFrequency / 440.0)));
    double targetFrequency = interpretedFrequency;
    if (const auto* profile = activeInstrumentProfile()) {
        int mappedNote = 0;
        if (!profile->mapNote(note, mappedNote)) {
            candidateNote_ = -1;
            candidateNoteFrames_ = 0;
            if (activeNote_ >= 0) {
                emitNoteOff(events, sampleOffset);
                if (activeNotePitchBend_) emitPitchBendCenter(events, sampleOffset);
                activeNote_ = -1;
                activeNotePitchBend_ = false;
            }
            return;
        }
        note = mappedNote;
        targetFrequency *= std::pow(2.0, static_cast<double>(profile->octaveTranspose));
    }
    if (note < 0 || note > 127) {
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
        if (activeNote_ >= 0) {
            emitNoteOff(events, sampleOffset);
            if (activeNotePitchBend_) emitPitchBendCenter(events, sampleOffset);
            activeNote_ = -1;
            activeNotePitchBend_ = false;
        }
        return;
    }

    // Require two consecutive analysis hops before changing MIDI note numbers.
    // Keep the current note and express the transition with pitch bend meanwhile.
    if (activeNote_ < 0) {
        if (candidateNote_ == note) {
            ++candidateNoteFrames_;
        } else {
            candidateNote_ = note;
            candidateNoteFrames_ = 1;
        }
        if (candidateNoteFrames_ < noteStabilityFrames_) return;

        activeNote_ = note;
        activeNoteChannel_ = midiChannel_;
        const auto* profile = activeInstrumentProfile();
        activeNotePitchBend_ = profile == nullptr || profile->supportsPitchBend;
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
        // Pitch bend is channel-wide: establish the tuned pitch before NoteOn
        // so the first sample is not briefly played at the equal-tempered note.
        emitPitchBend(events, sampleOffset, activeNote_, targetFrequency);
        emitNoteOn(events, sampleOffset, activeNote_);
        return;
    }

    if (note != activeNote_) {
        if (candidateNote_ == note) {
            ++candidateNoteFrames_;
        } else {
            candidateNote_ = note;
            candidateNoteFrames_ = 1;
        }

        const bool largeJump = std::abs(note - activeNote_) >= 4;
        if (candidateNoteFrames_ < noteStabilityFrames_ && !largeJump) {
            emitPitchBend(events, sampleOffset, activeNote_, targetFrequency);
            return;
        }

        emitNoteOff(events, sampleOffset);
        activeNote_ = note;
        activeNoteChannel_ = midiChannel_;
        // Keep the same channel bend state, but set the new note's bend before
        // its NoteOn to avoid a transient pitch error on note transitions.
        emitPitchBend(events, sampleOffset, activeNote_, targetFrequency);
        emitNoteOn(events, sampleOffset, activeNote_);
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
        return;
    } else {
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
    }

    // Preserve glides and quarter-tone offsets at every analysis hop.
    emitPitchBend(events, sampleOffset, activeNote_, targetFrequency);
}

void HmsProcessor::updateParametersAtOffset(
    Steinberg::Vst::IParameterChanges* changes, Steinberg::int32 offset,
    Steinberg::Vst::IEventList* events) noexcept {
    if (changes == nullptr) return;
    const auto queueCount = std::min<Steinberg::int32>(
        changes->getParameterCount(), static_cast<Steinberg::int32>(parameterPointCursors_.size()));
    for (Steinberg::int32 i = 0; i < queueCount; ++i) {
        auto* queue = changes->getParameterData(i);
        if (queue == nullptr) continue;
        auto& cursor = parameterPointCursors_[static_cast<std::size_t>(i)];
        while (cursor < queue->getPointCount()) {
            Steinberg::Vst::ParamValue value = 0.0;
            Steinberg::int32 sampleOffset = 0;
            if (queue->getPoint(cursor, sampleOffset, value) != Steinberg::kResultTrue) {
                ++cursor;
                continue;
            }
            if (sampleOffset > offset) break;
            ++cursor;
            value = std::clamp(value, 0.0, 1.0);
            const int oldMode = inputMode_;
            const int oldChannel = midiChannel_;
            const int oldTarget = targetInstrument_;
            const int oldBendRange = pitchBendRangeSemitones_;
            const bool oldBypass = bypass_;
            const double oldManualTempo = manualTempoBpm_;
            const bool oldHostTempoSync = hostTempoSync_;
            const bool oldCaptureEnabled = captureEnabled_;
            const bool oldVirtualMidi = virtualMidiEnabled_;
            switch (queue->getParameterId()) {
            case kMaqamParameter:
                maqamIndex_ = static_cast<int>(std::lround(value * 7.0));
                break;
            case kTonicParameter:
                tonic_ = static_cast<int>(std::lround(value * 11.0));
                break;
            case kInterpretationParameter:
                interpretationMode_ = static_cast<int>(std::lround(value * 2.0));
                break;
            case kGateThresholdParameter: {
                const double gateDb = -60.0 + value * 42.0;
                minimumRms_ = std::pow(10.0, gateDb / 20.0);
                break;
            }
            case kPitchBendRangeParameter:
                pitchBendRangeSemitones_ = 1 + static_cast<int>(std::lround(value * 11.0));
                break;
            case kBypassParameter:
                bypass_ = value >= 0.5;
                break;
            case kMidiChannelParameter:
                midiChannel_ = static_cast<int>(std::lround(value * 15.0));
                break;
            case kMidiVelocityParameter:
                midiVelocity_ = 1 + static_cast<int>(std::lround(value * 126.0));
                break;
            case kNoteStabilityParameter:
                noteStabilityFrames_ = 1 + static_cast<int>(std::lround(value * 4.0));
                break;
            case kInputModeParameter:
                inputMode_ = static_cast<int>(std::lround(
                    value * static_cast<double>(kInputModeOptionCount - 1)));
                break;
            case kTargetInstrumentParameter:
                targetInstrument_ = static_cast<int>(std::lround(
                    value * static_cast<double>(kTargetInstrumentOptionCount - 1)));
                activeInstrumentProfileIndex_ = profileIndexForTarget(targetInstrument_);
                break;
            case kVirtualMidiKeyboardParameter:
                virtualMidiEnabled_ = value >= 0.5;
                virtualMidiWorker_.setEnabled(virtualMidiEnabled_);
                break;
            case kCaptureEnabledParameter:
                captureEnabled_ = value >= 0.5;
                break;
            case kManualTempoParameter:
                manualTempoBpm_ = std::clamp(20.0 + value * 280.0, 20.0, 300.0);
                break;
            case kHostTempoSyncParameter:
                hostTempoSync_ = value >= 0.5;
                break;
            default:
                continue;
            }

            const int captureSource = inputMode_ == 1 ? 0 : inputMode_ == 3 ? 2 :
                inputMode_ == 4 ? 3 : inputMode_ == 5 ? 4 : 1;
            captureWorker_.setNextTakeOptions(maqamIndex_, tonic_, interpretationMode_,
                captureSource, targetInstrument_, midiChannel_);
            const auto eventOffset = std::max<Steinberg::int32>(0, sampleOffset);
            if (virtualMidiEnabled_ != oldVirtualMidi && activeNote_ >= 0) {
                closeActiveNote(events, eventOffset);
                resetTracker();
            }
            if (inputMode_ != oldMode) {
                closeActiveNote(events, eventOffset);
                pitchTracker_.reset();
                percussionDetector_.reset();
                percussionNoteSamplesRemaining_ = 0;
                switch (inputMode_) {
                case 1: pitchTracker_.setFrequencyRange(70.0, 650.0); break;
                case 2: pitchTracker_.setFrequencyRange(65.0, 1100.0); break;
                case 3: pitchTracker_.setFrequencyRange(50.0, 1500.0); break;
                case 5: pitchTracker_.setFrequencyRange(50.0, 1500.0); break;
                default: pitchTracker_.setFrequencyRange(80.0, 800.0); break;
                }
                candidateNote_ = -1;
                candidateNoteFrames_ = 0;
                unvoicedFrames_ = 0;
            }
            if (midiChannel_ != oldChannel || targetInstrument_ != oldTarget) {
                closeActiveNote(events, eventOffset);
                lastSentPitchBendRange_ = 0;
                candidateNote_ = -1;
                candidateNoteFrames_ = 0;
                unvoicedFrames_ = 0;
            }
            if (pitchBendRangeSemitones_ != oldBendRange) lastSentPitchBendRange_ = 0;
            if (captureEnabled_ != oldCaptureEnabled)
                (void)captureWorker_.requestCapture(captureEnabled_);
            if (manualTempoBpm_ != oldManualTempo || hostTempoSync_ != oldHostTempoSync) {
                activeTempoBpm_ = manualTempoBpm_;
                (void)captureWorker_.setTempoBpm(activeTempoBpm_);
            }
            if (!oldBypass && bypass_) {
                closeActiveNote(events, eventOffset);
                resetTracker();
            }
            const auto* profile = activeInstrumentProfile();
            const bool supportsBend = profile == nullptr || profile->supportsPitchBend;
            if (!bypass_ && inputMode_ != 4 && supportsBend &&
                lastSentPitchBendRange_ != pitchBendRangeSemitones_) {
                emitPitchBendRange(events, eventOffset);
                lastSentPitchBendRange_ = pitchBendRangeSemitones_;
            }
        }
    }
}

void HmsProcessor::emitNoteOn(Steinberg::Vst::IEventList* events,
                              Steinberg::int32 offset, int note, int velocityOverride) {
    const int velocity = velocityOverride > 0 ? velocityOverride : midiVelocity_;
    if (events != nullptr) {
    Steinberg::Vst::Event event{};
    event.busIndex = 0;
    event.sampleOffset = offset;
    event.type = Steinberg::Vst::Event::kNoteOnEvent;
    event.noteOn.channel = static_cast<Steinberg::int16>(activeNoteChannel_);
    event.noteOn.pitch = static_cast<Steinberg::int16>(note);
    event.noteOn.tuning = 0.0f;
    event.noteOn.velocity = static_cast<Steinberg::Vst::ParamValue>(velocity) / 127.0;
    event.noteOn.length = 0;
    event.noteOn.noteId = -1;
    events->addEvent(event);
    }
    queueVirtualMidi(hms::core::MidiProjectionKind::NoteOn, activeNoteChannel_, note, velocity);
}

void HmsProcessor::emitNoteOff(Steinberg::Vst::IEventList* events,
                               Steinberg::int32 offset) {
    if (activeNote_ < 0) return;
    if (events != nullptr) {
    Steinberg::Vst::Event event{};
    event.busIndex = 0;
    event.sampleOffset = offset;
    event.type = Steinberg::Vst::Event::kNoteOffEvent;
    event.noteOff.channel = static_cast<Steinberg::int16>(activeNoteChannel_);
    event.noteOff.pitch = static_cast<Steinberg::int16>(activeNote_);
    event.noteOff.velocity = 0.0f;
    event.noteOff.noteId = -1;
    event.noteOff.tuning = 0.0f;
    events->addEvent(event);
    }
    queueVirtualMidi(hms::core::MidiProjectionKind::NoteOff, activeNoteChannel_, activeNote_, 0);
}

void HmsProcessor::emitPitchBend(Steinberg::Vst::IEventList* events,
                                 Steinberg::int32 offset, int note, double frequencyHz) {
    const auto* profile = activeInstrumentProfile();
    if (!(frequencyHz > 0.0) || (profile != nullptr && !profile->supportsPitchBend)) return;
    const double cents = 1200.0 * std::log2(frequencyHz / midiFrequency(note));
    const double normalized = std::clamp(
        cents / (100.0 * static_cast<double>(pitchBendRangeSemitones_)), -1.0, 1.0);
    const int bend14 = static_cast<int>(std::lround(8192.0 + normalized * 8191.0));

    if (events != nullptr) {
        Steinberg::Vst::Event event{};
        event.busIndex = 0;
        event.sampleOffset = offset;
        event.type = Steinberg::Vst::Event::kLegacyMIDICCOutEvent;
        event.midiCCOut.controlNumber = static_cast<Steinberg::uint8>(Steinberg::Vst::kPitchBend);
        event.midiCCOut.channel = static_cast<Steinberg::uint8>(activeNoteChannel_);
        event.midiCCOut.value = static_cast<Steinberg::int8>(bend14 & 0x7f);
        event.midiCCOut.value2 = static_cast<Steinberg::int8>((bend14 >> 7) & 0x7f);
        events->addEvent(event);
    }
    queueVirtualMidi(hms::core::MidiProjectionKind::PitchBend, activeNoteChannel_, 0, bend14);
}

void HmsProcessor::emitPitchBendCenter(Steinberg::Vst::IEventList* events,
                                           Steinberg::int32 offset) {
    if (events != nullptr) {
        Steinberg::Vst::Event event{};
        event.busIndex = 0;
        event.sampleOffset = offset;
        event.type = Steinberg::Vst::Event::kLegacyMIDICCOutEvent;
        event.midiCCOut.controlNumber = static_cast<Steinberg::uint8>(Steinberg::Vst::kPitchBend);
        event.midiCCOut.channel = static_cast<Steinberg::uint8>(activeNoteChannel_);
        event.midiCCOut.value = 0;
        event.midiCCOut.value2 = 64;
        events->addEvent(event);
    }
    queueVirtualMidi(hms::core::MidiProjectionKind::PitchBend, activeNoteChannel_, 0, 8192);
}

void HmsProcessor::emitPitchBendRange(Steinberg::Vst::IEventList* events,
                                      Steinberg::int32 offset) {
    const Steinberg::uint8 controls[6] = {
        Steinberg::Vst::kCtrlRPNSelectMSB,
        Steinberg::Vst::kCtrlRPNSelectLSB,
        Steinberg::Vst::kCtrlDataEntryMSB,
        Steinberg::Vst::kCtrlDataEntryLSB,
        Steinberg::Vst::kCtrlRPNSelectMSB,
        Steinberg::Vst::kCtrlRPNSelectLSB
    };
    const Steinberg::int8 values[6] = {
        0, 0, static_cast<Steinberg::int8>(pitchBendRangeSemitones_), 0, 127, 127
    };
    for (std::size_t i = 0; i < 6; ++i) {
        if (events != nullptr) {
            Steinberg::Vst::Event event{};
            event.busIndex = 0;
            event.sampleOffset = offset;
            event.type = Steinberg::Vst::Event::kLegacyMIDICCOutEvent;
            event.midiCCOut.controlNumber = controls[i];
            event.midiCCOut.channel = static_cast<Steinberg::uint8>(midiChannel_);
            event.midiCCOut.value = values[i];
            event.midiCCOut.value2 = 0;
            events->addEvent(event);
        }
        queueVirtualMidi(hms::core::MidiProjectionKind::ControlChange, midiChannel_,
                         controls[i], static_cast<std::uint8_t>(values[i]));
    }
}
void HmsProcessor::queueVirtualMidi(hms::core::MidiProjectionKind kind, int channel,
                                    int data1, int data2) noexcept {
    if (!virtualMidiEnabled_ || channel < 0 || channel > 15 ||
        data1 < 0 || data1 > 127 || data2 < 0 || data2 > 16383) return;
    virtualMidiWorker_.enqueue({kind, 0, static_cast<std::uint8_t>(channel),
        static_cast<std::uint8_t>(data1), static_cast<std::uint16_t>(data2), 1.0});
}
} // namespace hms::vst3
