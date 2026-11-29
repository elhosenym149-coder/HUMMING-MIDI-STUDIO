#include "HmsProcessor.h"
#include "HmsIds.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"

#include <algorithm>
#include <cmath>
#include <limits>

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

HmsProcessor::HmsProcessor() {
    setControllerClass(kHmsControllerUID);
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
    addEventOutput(STR16("MIDI Output"), 16);
    return Steinberg::kResultOk;
}

Steinberg::tresult PLUGIN_API HmsProcessor::setupProcessing(Steinberg::Vst::ProcessSetup& setup) {
    const auto result = AudioEffect::setupProcessing(setup);
    if (result == Steinberg::kResultOk && setup.sampleRate > 0.0) {
        sampleRateHz_ = setup.sampleRate;
        resetTracker();
    }
    return result;
}

Steinberg::tresult PLUGIN_API HmsProcessor::setActive(Steinberg::TBool state) {
    if (state) {
        resetTracker();
    } else {
        activeNote_ = -1;
    }
    return AudioEffect::setActive(state);
}

Steinberg::tresult PLUGIN_API HmsProcessor::canProcessSampleSize(Steinberg::int32 symbolicSampleSize) {
    return (symbolicSampleSize == Steinberg::Vst::kSample32 ||
            symbolicSampleSize == Steinberg::Vst::kSample64)
        ? Steinberg::kResultTrue : Steinberg::kResultFalse;
}

Steinberg::uint32 PLUGIN_API HmsProcessor::getLatencySamples() {
    const std::size_t decimation = sampleRateHz_ > 96000.0 ? 4 :
                                   (sampleRateHz_ > 48000.0 ? 2 : 1);
    return static_cast<Steinberg::uint32>(kAnalysisFrameSize * decimation);
}

void HmsProcessor::resetTracker() noexcept {
    ring_.fill(0.0);
    orderedFrame_.fill(0.0);
    difference_.fill(0.0);
    normalized_.fill(1.0);
    writeIndex_ = 0;
    samplesSinceAnalysis_ = 0;
    samplesCollected_ = 0;
    activeNote_ = -1;
    unvoicedFrames_ = 0;
    lastSentPitchBendRange_ = 0;
}

Steinberg::tresult PLUGIN_API HmsProcessor::process(Steinberg::Vst::ProcessData& data) {
    updateParameters(data.inputParameterChanges);
    auto* events = data.outputEvents;
    if (bypass_) {
        if (activeNote_ >= 0) {
            emitNoteOff(events, 0);
            emitPitchBendCenter(events, 0);
        }
        resetTracker();
        return Steinberg::kResultOk;
    }
    if (events != nullptr && lastSentPitchBendRange_ != pitchBendRangeSemitones_) {
        emitPitchBendRange(events, 0);
        lastSentPitchBendRange_ = pitchBendRangeSemitones_;
    }
    if (data.numInputs < 1 || data.inputs == nullptr ||
        data.inputs[0].numChannels < 1 || data.numSamples <= 0) {
        return Steinberg::kResultOk;
    }
    if (data.symbolicSampleSize == Steinberg::Vst::kSample32) {
        const auto* samples = data.inputs[0].channelBuffers32[0];
        if (samples != nullptr) processFloat(samples, data.numSamples, events);
    } else if (data.symbolicSampleSize == Steinberg::Vst::kSample64) {
        const auto* samples = data.inputs[0].channelBuffers64[0];
        if (samples != nullptr) processDouble(samples, data.numSamples, events);
    }
    return Steinberg::kResultOk;
}

void HmsProcessor::processFloat(const float* samples, Steinberg::int32 count,
                                Steinberg::Vst::IEventList* events) {
    for (Steinberg::int32 i = 0; i < count; ++i) {
        processSample(static_cast<double>(samples[i]), i, events);
    }
}

void HmsProcessor::processDouble(const double* samples, Steinberg::int32 count,
                                 Steinberg::Vst::IEventList* events) {
    for (Steinberg::int32 i = 0; i < count; ++i) {
        processSample(samples[i], i, events);
    }
}

void HmsProcessor::processSample(double sample, Steinberg::int32 sampleOffset,
                                 Steinberg::Vst::IEventList* events) {
    if (!std::isfinite(sample)) sample = 0.0;
    ring_[writeIndex_] = sample;
    writeIndex_ = (writeIndex_ + 1) % kFrameSize;
    samplesCollected_ = std::min(samplesCollected_ + 1, kFrameSize);
    const std::size_t decimation = sampleRateHz_ > 96000.0 ? 4 :
                                   (sampleRateHz_ > 48000.0 ? 2 : 1);
    ++samplesSinceAnalysis_;

    if (samplesCollected_ < kAnalysisFrameSize * decimation ||
        samplesSinceAnalysis_ < kHopSize * decimation) return;
    samplesSinceAnalysis_ = 0;

    const Pitch pitch = estimatePitch();
    if (!pitch.voiced || pitch.confidence < kMinimumConfidence) {
        if (++unvoicedFrames_ >= 2 && activeNote_ >= 0) {
            emitNoteOff(events, sampleOffset);
            emitPitchBendCenter(events, sampleOffset);
            activeNote_ = -1;
        }
        return;
    }

    unvoicedFrames_ = 0;
    const double interpretedFrequency = interpretFrequency(pitch.frequencyHz);
    const int note = static_cast<int>(std::lround(
        69.0 + 12.0 * std::log2(interpretedFrequency / 440.0)));
    if (note < 0 || note > 127) {
        if (activeNote_ >= 0) {
            emitNoteOff(events, sampleOffset);
            emitPitchBendCenter(events, sampleOffset);
            activeNote_ = -1;
        }
        return;
    }

    if (activeNote_ != note) {
        if (activeNote_ >= 0) emitNoteOff(events, sampleOffset);
        emitPitchBend(events, sampleOffset, note, interpretedFrequency);
        emitNoteOn(events, sampleOffset, note);
        activeNote_ = note;
    } else {
        // Preserve glides and quarter-tone offsets at every analysis hop.
        emitPitchBend(events, sampleOffset, note, interpretedFrequency);
    }
}

void HmsProcessor::updateParameters(Steinberg::Vst::IParameterChanges* changes) noexcept {
    if (changes == nullptr) return;
    const Steinberg::int32 count = changes->getParameterCount();
    for (Steinberg::int32 i = 0; i < count; ++i) {
        auto* queue = changes->getParameterData(i);
        if (queue == nullptr || queue->getPointCount() < 1) continue;
        Steinberg::Vst::ParamValue value = 0.0;
        Steinberg::int32 sampleOffset = 0;
        for (Steinberg::int32 point = 0; point < queue->getPointCount(); ++point) {
            if (queue->getPoint(point, sampleOffset, value) != Steinberg::kResultTrue) {
                continue;
            }
            (void)sampleOffset;
            value = std::clamp(value, 0.0, 1.0);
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
            default:
                break;
            }
        }
    }
}

double HmsProcessor::interpretFrequency(double frequencyHz) const noexcept {
    if (interpretationMode_ == 0 || !(frequencyHz > 0.0)) return frequencyHz;

    static constexpr double scales[8][8] = {
        {0.0, 200.0, 350.0, 500.0, 700.0, 900.0, 1050.0, 1200.0}, // Rast
        {0.0, 150.0, 300.0, 500.0, 700.0, 850.0, 1000.0, 1200.0}, // Bayati
        {0.0, 100.0, 400.0, 500.0, 700.0, 800.0, 1100.0, 1200.0}, // Hijaz
        {0.0, 200.0, 300.0, 500.0, 700.0, 800.0, 1000.0, 1200.0}, // Nahawand
        {0.0, 150.0, 300.0, 450.0, 700.0, 800.0, 1000.0, 1200.0}, // Saba
        {0.0, 150.0, 350.0, 500.0, 700.0, 850.0, 1050.0, 1200.0}, // Sikah
        {0.0, 100.0, 300.0, 500.0, 700.0, 800.0, 1000.0, 1200.0}, // Kurd
        {0.0, 200.0, 400.0, 500.0, 700.0, 900.0, 1100.0, 1200.0}  // Ajam
    };

    const double inputMidi = 69.0 + 12.0 * std::log2(frequencyHz / 440.0);
    const double relativeCents = (inputMidi - static_cast<double>(tonic_)) * 100.0;
    const int baseOctave = static_cast<int>(std::floor(relativeCents / 1200.0));
    double nearestCents = relativeCents;
    double nearestDistance = std::numeric_limits<double>::max();
    const int safeMaqam = std::clamp(maqamIndex_, 0, 7);

    for (int octave = baseOctave - 1; octave <= baseOctave + 1; ++octave) {
        for (double interval : scales[safeMaqam]) {
            const double candidate = static_cast<double>(octave) * 1200.0 + interval;
            const double distance = std::abs(relativeCents - candidate);
            if (distance < nearestDistance) {
                nearestDistance = distance;
                nearestCents = candidate;
            }
        }
    }

    const double targetMidi = static_cast<double>(tonic_) + nearestCents / 100.0;
    const double correction = interpretationMode_ == 2 ? 1.0 : 0.35;
    const double correctedMidi = inputMidi + correction * (targetMidi - inputMidi);
    return 440.0 * std::pow(2.0, (correctedMidi - 69.0) / 12.0);
}

HmsProcessor::Pitch HmsProcessor::estimatePitch() noexcept {
    Pitch result{};
    const std::size_t decimation = sampleRateHz_ > 96000.0 ? 4 :
                                   (sampleRateHz_ > 48000.0 ? 2 : 1);
    constexpr std::size_t frameSize = kAnalysisFrameSize;
    const double effectiveRate = sampleRateHz_ / static_cast<double>(decimation);
    const std::size_t frameStart =
        (writeIndex_ + kFrameSize - frameSize * decimation) % kFrameSize;

    double energy = 0.0;
    for (std::size_t i = 0; i < frameSize; ++i) {
        const double value = ring_[(frameStart + i * decimation) % kFrameSize];
        orderedFrame_[i] = value;
        energy += value * value;
    }
    result.rms = std::sqrt(energy / static_cast<double>(frameSize));
    if (result.rms < minimumRms_) return result;

    const auto minLag = static_cast<std::size_t>(
        std::max(2.0, std::floor(effectiveRate / kMaximumFrequencyHz)));
    const auto maxLag = static_cast<std::size_t>(
        std::ceil(effectiveRate / kMinimumFrequencyHz));
    if (maxLag >= frameSize / 2 || minLag >= maxLag) return result;

    const std::size_t comparisonSize = frameSize - maxLag;
    difference_.fill(0.0);
    normalized_.fill(1.0);
    for (std::size_t lag = 1; lag <= maxLag; ++lag) {
        double sum = 0.0;
        for (std::size_t i = 0; i < comparisonSize; ++i) {
            const double delta = orderedFrame_[i] - orderedFrame_[i + lag];
            sum += delta * delta;
        }
        difference_[lag] = sum;
    }

    double runningSum = 0.0;
    for (std::size_t lag = 1; lag <= maxLag; ++lag) {
        runningSum += difference_[lag];
        if (runningSum > std::numeric_limits<double>::epsilon()) {
            normalized_[lag] = difference_[lag] * static_cast<double>(lag) / runningSum;
        }
    }

    std::size_t selectedLag = 0;
    for (std::size_t lag = minLag; lag <= maxLag; ++lag) {
        if (normalized_[lag] < kYinThreshold) {
            selectedLag = lag;
            while (selectedLag < maxLag &&
                   normalized_[selectedLag + 1] < normalized_[selectedLag]) ++selectedLag;
            break;
        }
    }
    if (selectedLag == 0) {
        selectedLag = minLag;
        for (std::size_t lag = minLag + 1; lag <= maxLag; ++lag) {
            if (normalized_[lag] < normalized_[selectedLag]) selectedLag = lag;
        }
    }

    const double score = normalized_[selectedLag];
    if (!std::isfinite(score) || score > kMaximumAcceptedCmnd) return result;

    double offset = 0.0;
    if (selectedLag > 1 && selectedLag < maxLag) {
        offset = parabolicOffset(normalized_[selectedLag - 1],
                                 normalized_[selectedLag],
                                 normalized_[selectedLag + 1]);
    }
    const double period = static_cast<double>(selectedLag) + offset;
    result.frequencyHz = effectiveRate / period;
    result.confidence = std::clamp(1.0 - score, 0.0, 1.0);
    result.voiced = std::isfinite(result.frequencyHz) &&
                    result.frequencyHz >= kMinimumFrequencyHz &&
                    result.frequencyHz <= kMaximumFrequencyHz;
    return result;
}

void HmsProcessor::emitNoteOn(Steinberg::Vst::IEventList* events,
                              Steinberg::int32 offset, int note) {
    if (events == nullptr) return;
    Steinberg::Vst::Event event{};
    event.busIndex = 0;
    event.sampleOffset = offset;
    event.type = Steinberg::Vst::Event::kNoteOnEvent;
    event.noteOn.channel = 0;
    event.noteOn.pitch = static_cast<Steinberg::int16>(note);
    event.noteOn.tuning = 0.0f;
    event.noteOn.velocity = 0.8f;
    event.noteOn.length = 0;
    event.noteOn.noteId = -1;
    events->addEvent(event);
}

void HmsProcessor::emitNoteOff(Steinberg::Vst::IEventList* events,
                               Steinberg::int32 offset) {
    if (events == nullptr || activeNote_ < 0) return;
    Steinberg::Vst::Event event{};
    event.busIndex = 0;
    event.sampleOffset = offset;
    event.type = Steinberg::Vst::Event::kNoteOffEvent;
    event.noteOff.channel = 0;
    event.noteOff.pitch = static_cast<Steinberg::int16>(activeNote_);
    event.noteOff.velocity = 0.0f;
    event.noteOff.noteId = -1;
    event.noteOff.tuning = 0.0f;
    events->addEvent(event);
}

void HmsProcessor::emitPitchBend(Steinberg::Vst::IEventList* events,
                                 Steinberg::int32 offset, int note, double frequencyHz) {
    if (events == nullptr || !(frequencyHz > 0.0)) return;
    const double cents = 1200.0 * std::log2(frequencyHz / midiFrequency(note));
    const double normalized = std::clamp(
        cents / (100.0 * static_cast<double>(pitchBendRangeSemitones_)), -1.0, 1.0);
    const int bend14 = static_cast<int>(std::lround(8192.0 + normalized * 8191.0));

    Steinberg::Vst::Event event{};
    event.busIndex = 0;
    event.sampleOffset = offset;
    event.type = Steinberg::Vst::Event::kLegacyMIDICCOutEvent;
    event.midiCCOut.controlNumber = static_cast<Steinberg::uint8>(Steinberg::Vst::kPitchBend);
    event.midiCCOut.channel = 0;
    event.midiCCOut.value = static_cast<Steinberg::int8>(bend14 & 0x7f);
    event.midiCCOut.value2 = static_cast<Steinberg::int8>((bend14 >> 7) & 0x7f);
    events->addEvent(event);
}

void HmsProcessor::emitPitchBendCenter(Steinberg::Vst::IEventList* events,
                                           Steinberg::int32 offset) {
    if (events == nullptr) return;
    Steinberg::Vst::Event event{};
    event.busIndex = 0;
    event.sampleOffset = offset;
    event.type = Steinberg::Vst::Event::kLegacyMIDICCOutEvent;
    event.midiCCOut.controlNumber = static_cast<Steinberg::uint8>(Steinberg::Vst::kPitchBend);
    event.midiCCOut.channel = 0;
    event.midiCCOut.value = 0;
    event.midiCCOut.value2 = 64;
    events->addEvent(event);
}

void HmsProcessor::emitPitchBendRange(Steinberg::Vst::IEventList* events,
                                      Steinberg::int32 offset) {
    if (events == nullptr) return;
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
        Steinberg::Vst::Event event{};
        event.busIndex = 0;
        event.sampleOffset = offset;
        event.type = Steinberg::Vst::Event::kLegacyMIDICCOutEvent;
        event.midiCCOut.controlNumber = controls[i];
        event.midiCCOut.channel = 0;
        event.midiCCOut.value = values[i];
        event.midiCCOut.value2 = 0;
        events->addEvent(event);
    }
}

} // namespace hms::vst3
