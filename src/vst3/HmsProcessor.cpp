#include "HmsProcessor.h"
#include "HmsIds.h"
#include "dsp/MaqamInterpreter.h"
#include "core/InstrumentProfileCatalog.h"

#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"

#include <algorithm>
#include <cmath>
#include <cstring>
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

HmsProcessor::HmsProcessor()
    : instrumentProfiles_(hms::core::InstrumentProfileCatalog::builtIn()) {
    setControllerClass(kHmsControllerUID);
}

int HmsProcessor::profileIndexForTarget(int targetInstrument) noexcept {
    // Indices match the Target Instrument StringListParameter in HmsController.
    switch (targetInstrument) {
    case 2: case 3: case 4: return 1; // acoustic/electric/classical guitar
    case 5: case 6: case 7: return 2; // electric/acoustic/synth bass
    case 8: case 9: case 10: return 0; // piano/electric piano/organ
    case 12: return 3; // violin
    case 17: return 4; // flute/piccolo
    case 26: return 5; // oud
    case 27: return 6; // qanun
    case 28: case 29: return 7; // ney/kawala
    case 36: case 37: case 38: case 39: case 40: case 41: return 8; // drum kit and hand percussion
    default: return -1; // voice, auto, and currently unprofiled targets
    }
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
        pitchTracker_.setSampleRate(setup.sampleRate);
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
    const auto analysisLatency = pitchTracker_.latencySamples();
    const auto hopLatency = analysisLatency / 4;
    return static_cast<Steinberg::uint32>(
        analysisLatency + hopLatency * static_cast<std::size_t>(noteStabilityFrames_ - 1));
}


Steinberg::tresult PLUGIN_API HmsProcessor::getState(Steinberg::IBStream* state) {
    if (state == nullptr) return Steinberg::kInvalidArgument;
    Steinberg::int32 magic = 0x484D5031; // HMP1
    Steinberg::int32 version = 2;
    Steinberg::int32 values[] = {
        maqamIndex_, tonic_, interpretationMode_, pitchBendRangeSemitones_,
        midiChannel_, midiVelocity_, noteStabilityFrames_, bypass_ ? 1 : 0,
        targetInstrument_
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
    return Steinberg::kResultOk;
}

Steinberg::tresult PLUGIN_API HmsProcessor::setState(Steinberg::IBStream* state) {
    if (state == nullptr) return Steinberg::kInvalidArgument;
    Steinberg::int32 magic = 0;
    Steinberg::int32 version = 0;
    Steinberg::int32 values[9]{};
    Steinberg::int32 read = 0;
    if (state->read(&magic, sizeof(magic), &read) != Steinberg::kResultOk ||
        read != sizeof(magic) || magic != 0x484D5031) return Steinberg::kResultFalse;
    if (state->read(&version, sizeof(version), &read) != Steinberg::kResultOk ||
        read != sizeof(version) || (version != 1 && version != 2)) return Steinberg::kResultFalse;
    const Steinberg::int32 valueCount = version == 1 ? 8 : 9;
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
    if (values[0] < 0 || values[0] > 7 || values[1] < 0 || values[1] > 11 ||
        values[2] < 0 || values[2] > 2 || values[3] < 1 || values[3] > 12 ||
        values[4] < 0 || values[4] > 15 || values[5] < 1 || values[5] > 127 ||
        values[6] < 1 || values[6] > 5 || values[7] < 0 || values[7] > 1 ||
        (version == 2 && (values[8] < 0 || values[8] >= kTargetInstrumentOptionCount))) {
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
    targetInstrument_ = version == 2 ? values[8] : 0;
    activeInstrumentProfileIndex_ = profileIndexForTarget(targetInstrument_);
    minimumRms_ = gate;
    resetTracker();
    return Steinberg::kResultOk;
}

void HmsProcessor::closeActiveNote(Steinberg::Vst::IEventList* events,
                                     Steinberg::int32 offset) noexcept {
    if (activeNote_ >= 0) {
        emitNoteOff(events, offset);
        emitPitchBendCenter(events, offset);
        activeNote_ = -1;
    }
}

void HmsProcessor::resetTracker() noexcept {
    pitchTracker_.reset();
    activeNote_ = -1;
    activeNoteChannel_ = midiChannel_;
    candidateNote_ = -1;
    candidateNoteFrames_ = 0;
    unvoicedFrames_ = 0;
    lastSentPitchBendRange_ = 0;
}

Steinberg::tresult PLUGIN_API HmsProcessor::process(Steinberg::Vst::ProcessData& data) {
    auto* events = data.outputEvents;
    // A channel change must terminate the previous note on its original channel.
    // Otherwise a held note can remain stuck in the destination instrument while
    // subsequent events are sent to the newly selected channel.
    const int previousChannel = midiChannel_;
    const int previousTargetInstrument = targetInstrument_;
    updateParameters(data.inputParameterChanges);
    if (midiChannel_ != previousChannel || targetInstrument_ != previousTargetInstrument) {
        closeActiveNote(events, 0);
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
        unvoicedFrames_ = 0;
    }
    if (bypass_) {
        closeActiveNote(events, 0);
        resetTracker();
    }
    const auto* selectedProfile = activeInstrumentProfile();
    const bool supportsPitchBend = selectedProfile == nullptr || selectedProfile->supportsPitchBend;
    if (!bypass_ && supportsPitchBend && events != nullptr &&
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
            if (!bypass_) processFloat(samples, data.numSamples, events);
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
            if (!bypass_) processDouble(samples, data.numSamples, events);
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
    hms::dsp::PitchEstimate pitch{};
    if (!pitchTracker_.pushSample(sample, minimumRms_, pitch)) return;

    if (!pitch.voiced || pitch.confidence < kMinimumConfidence) {
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
        if (++unvoicedFrames_ >= 2 && activeNote_ >= 0) {
            emitNoteOff(events, sampleOffset);
            emitPitchBendCenter(events, sampleOffset);
            activeNote_ = -1;
        }
        return;
    }

    unvoicedFrames_ = 0;
    const double interpretedFrequency = hms::dsp::MaqamInterpreter::apply(
        pitch.frequencyHz, maqamIndex_, tonic_,
        static_cast<hms::dsp::InterpretationMode>(interpretationMode_));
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
                emitPitchBendCenter(events, sampleOffset);
                activeNote_ = -1;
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
            emitPitchBendCenter(events, sampleOffset);
            activeNote_ = -1;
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
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
        emitNoteOn(events, sampleOffset, activeNote_);
        emitPitchBend(events, sampleOffset, activeNote_, targetFrequency);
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
        emitNoteOn(events, sampleOffset, activeNote_);
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
    } else {
        candidateNote_ = -1;
        candidateNoteFrames_ = 0;
    }

    // Preserve glides and quarter-tone offsets at every analysis hop.
    emitPitchBend(events, sampleOffset, activeNote_, interpretedFrequency);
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
            case kMidiChannelParameter:
                midiChannel_ = static_cast<int>(std::lround(value * 15.0));
                break;
            case kMidiVelocityParameter:
                midiVelocity_ = 1 + static_cast<int>(std::lround(value * 126.0));
                break;
            case kNoteStabilityParameter:
                noteStabilityFrames_ = 1 + static_cast<int>(std::lround(value * 4.0));
                break;
            case kTargetInstrumentParameter:
                targetInstrument_ = static_cast<int>(std::lround(
                    value * static_cast<double>(kTargetInstrumentOptionCount - 1)));
                activeInstrumentProfileIndex_ = profileIndexForTarget(targetInstrument_);
                break;
            default:
                break;
            }
        }
    }
}

void HmsProcessor::emitNoteOn(Steinberg::Vst::IEventList* events,
                              Steinberg::int32 offset, int note) {
    if (events == nullptr) return;
    Steinberg::Vst::Event event{};
    event.busIndex = 0;
    event.sampleOffset = offset;
    event.type = Steinberg::Vst::Event::kNoteOnEvent;
    event.noteOn.channel = static_cast<Steinberg::int16>(activeNoteChannel_);
    event.noteOn.pitch = static_cast<Steinberg::int16>(note);
    event.noteOn.tuning = 0.0f;
    event.noteOn.velocity = static_cast<Steinberg::Vst::ParamValue>(midiVelocity_) / 127.0;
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
    event.noteOff.channel = static_cast<Steinberg::int16>(activeNoteChannel_);
    event.noteOff.pitch = static_cast<Steinberg::int16>(activeNote_);
    event.noteOff.velocity = 0.0f;
    event.noteOff.noteId = -1;
    event.noteOff.tuning = 0.0f;
    events->addEvent(event);
}

void HmsProcessor::emitPitchBend(Steinberg::Vst::IEventList* events,
                                 Steinberg::int32 offset, int note, double frequencyHz) {
    const auto* profile = activeInstrumentProfile();
    if (events == nullptr || !(frequencyHz > 0.0) ||
        (profile != nullptr && !profile->supportsPitchBend)) return;
    const double cents = 1200.0 * std::log2(frequencyHz / midiFrequency(note));
    const double normalized = std::clamp(
        cents / (100.0 * static_cast<double>(pitchBendRangeSemitones_)), -1.0, 1.0);
    const int bend14 = static_cast<int>(std::lround(8192.0 + normalized * 8191.0));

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

void HmsProcessor::emitPitchBendCenter(Steinberg::Vst::IEventList* events,
                                           Steinberg::int32 offset) {
    if (events == nullptr) return;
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
        event.midiCCOut.channel = static_cast<Steinberg::uint8>(midiChannel_);
        event.midiCCOut.value = values[i];
        event.midiCCOut.value2 = 0;
        events->addEvent(event);
    }
}

} // namespace hms::vst3
