#include "HmsProcessor.h"

#include "public.sdk/source/vst/hosting/eventlist.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "HmsIds.h"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace Steinberg;
    using namespace Steinberg::Vst;

    constexpr double sampleRate = 44100.0;
    constexpr int blockSize = 512;
    constexpr int voicedSamples = static_cast<int>(sampleRate * 0.45);
    constexpr int silenceSamples = static_cast<int>(sampleRate * 0.12);
    constexpr double frequency = 220.0;

    hms::vst3::HmsProcessor processor;
    if (processor.initialize(nullptr) != kResultOk) {
        std::cerr << "Processor initialization failed\n";
        return 1;
    }

    ProcessSetup setup{};
    setup.processMode = kRealtime;
    setup.symbolicSampleSize = kSample32;
    setup.maxSamplesPerBlock = blockSize;
    setup.sampleRate = sampleRate;
    if (processor.setupProcessing(setup) != kResultOk ||
        processor.getLatencySamples() != 2560 ||
        processor.setActive(true) != kResultOk) {
        std::cerr << "Processor activation failed\n";
        return 1;
    }

    EventList events(256);
    AudioBusBuffers input{};
    input.numChannels = 1;
    std::vector<Sample32> audio(blockSize, 0.0f);
    Sample32* channel = audio.data();
    input.channelBuffers32 = &channel;

    AudioBusBuffers output{};
    output.numChannels = 1;
    std::vector<Sample32> outputAudio(blockSize, 0.0f);
    Sample32* outputChannel = outputAudio.data();
    output.channelBuffers32 = &outputChannel;

    ProcessData data{};
    data.processMode = kRealtime;
    data.symbolicSampleSize = kSample32;
    data.numSamples = blockSize;
    data.numInputs = 1;
    data.inputs = &input;
    data.numOutputs = 1;
    data.outputs = &output;
    data.outputEvents = &events;
    ParameterChanges statusOutput(4);
    data.outputParameterChanges = &statusOutput;

    bool sawNoteOn = false;
    bool sawVirtualMidiOffStatus = false;
    bool sawNoteOff = false;
    bool sawPitchBend = false;
    bool sawPitchBendRangeRpn = false;
    bool sawBendImmediatelyBeforeFirstNoteOn = false;
    int noteOnCount = 0;
    int noteOffCount = 0;

    const int totalSamples = voicedSamples + silenceSamples;
    for (int blockStart = 0; blockStart < totalSamples; blockStart += blockSize) {
        for (int i = 0; i < blockSize; ++i) {
            const int absoluteSample = blockStart + i;
            if (absoluteSample < voicedSamples) {
                const double phase = 2.0 * 3.14159265358979323846 * frequency *
                    static_cast<double>(absoluteSample) / sampleRate;
                audio[static_cast<std::size_t>(i)] =
                    static_cast<Sample32>(0.25 * std::sin(phase));
            } else {
                audio[static_cast<std::size_t>(i)] = 0.0f;
            }
        }

        events.clear();
        if (processor.process(data) != kResultOk) {
            std::cerr << "Processor rejected an audio block\n";
            return 1;
        }
        if (blockStart == 0) {
            auto* statusQueue = statusOutput.getParameterData(0);
            Steinberg::Vst::ParamValue statusValue = -1.0;
            Steinberg::int32 statusPoint = 0;
            Steinberg::int32 statusOffset = -1;
            if (statusQueue != nullptr && statusQueue->getParameterId() ==
                    hms::vst3::kVirtualMidiStatusParameter &&
                statusQueue->getPoint(0, statusOffset, statusValue) == kResultTrue &&
                statusOffset == 0 && std::abs(statusValue) < 1.0e-9) {
                sawVirtualMidiOffStatus = true;
            }
            data.outputParameterChanges = nullptr;
        }

        for (int i = 0; i < blockSize; ++i) {
            if (std::abs(outputAudio[static_cast<std::size_t>(i)] -
                         audio[static_cast<std::size_t>(i)]) > 1.0e-7f) {
                std::cerr << "Audio pass-through changed sample " << i << "\n";
                return 1;
            }
        }

        for (int32 eventIndex = 0; eventIndex < events.getEventCount(); ++eventIndex) {
            Event event{};
            if (events.getEvent(eventIndex, event) != kResultTrue) continue;

            if (event.type == Event::kNoteOnEvent) {
                if (eventIndex > 0) {
                    Event previous{};
                    if (events.getEvent(eventIndex - 1, previous) == kResultTrue &&
                        previous.type == Event::kLegacyMIDICCOutEvent &&
                        previous.midiCCOut.controlNumber == kPitchBend &&
                        previous.sampleOffset == event.sampleOffset) {
                        sawBendImmediatelyBeforeFirstNoteOn = true;
                    }
                }
                sawNoteOn = true;
                ++noteOnCount;
                if (event.noteOn.pitch != 57 || event.noteOn.channel != 0 ||
                    std::abs(event.noteOn.velocity - (80.0f / 127.0f)) > 0.01f) {
                    std::cerr << "Unexpected MIDI note-on pitch/channel/velocity\n";
                    return 1;
                }
            } else if (event.type == Event::kNoteOffEvent) {
                sawNoteOff = true;
                ++noteOffCount;
                if (event.noteOff.pitch != 57 || event.noteOff.channel != 0) {
                    std::cerr << "Unexpected MIDI note-off pitch/channel\n";
                    return 1;
                }
            } else if (event.type == Event::kLegacyMIDICCOutEvent) {
                if (event.midiCCOut.controlNumber == kPitchBend) {
                    sawPitchBend = true;
                }
                if (event.midiCCOut.controlNumber == kCtrlRPNSelectMSB &&
                    event.midiCCOut.value == 0) {
                    sawPitchBendRangeRpn = true;
                }
            }
        }
    }

    processor.setActive(false);

    if (!sawVirtualMidiOffStatus) {
        std::cerr << "Virtual MIDI status parameter did not report Off when disabled\n";
        return 1;
    }
    if (!sawNoteOn || !sawNoteOff || !sawPitchBend || !sawPitchBendRangeRpn ||
        !sawBendImmediatelyBeforeFirstNoteOn || noteOnCount != 1 || noteOffCount != 1) {
        std::cerr << "Expected one MIDI note-on/off, pitch bend, and pitch-bend-range RPN; "
                  << "got note-ons=" << noteOnCount << " note-offs=" << noteOffCount
                  << " pitch-bend=" << sawPitchBend
                  << " RPN=" << sawPitchBendRangeRpn << "\n";
        return 1;
    }

    // Verify a MIDI-channel automation point closes the currently held note
    // at the exact sample offset, rather than applying the final block value
    // to the entire block.
    hms::vst3::HmsProcessor automatedProcessor;
    if (automatedProcessor.initialize(nullptr) != kResultOk ||
        automatedProcessor.setupProcessing(setup) != kResultOk ||
        automatedProcessor.setActive(true) != kResultOk) {
        std::cerr << "Automation processor activation failed\n";
        return 1;
    }
    data.inputParameterChanges = nullptr;
    bool automationNoteStarted = false;
    for (int block = 0; block < 50 && !automationNoteStarted; ++block) {
        for (int i = 0; i < blockSize; ++i) {
            const int absoluteSample = block * blockSize + i;
            const double phase = 2.0 * 3.14159265358979323846 * frequency *
                static_cast<double>(absoluteSample) / sampleRate;
            audio[static_cast<std::size_t>(i)] =
                static_cast<Sample32>(0.25 * std::sin(phase));
        }
        events.clear();
        if (automatedProcessor.process(data) != kResultOk) {
            std::cerr << "Automation warm-up block failed\n";
            return 1;
        }
        for (int32 i = 0; i < events.getEventCount(); ++i) {
            Event event{};
            if (events.getEvent(i, event) == kResultTrue &&
                event.type == Event::kNoteOnEvent) automationNoteStarted = true;
        }
    }
    if (!automationNoteStarted) {
        std::cerr << "Automation test could not establish a held note\n";
        return 1;
    }

    ParameterChanges automation(4);
    int queueIndex = 0;
    auto* channelQueue = automation.addParameterData(hms::vst3::kMidiChannelParameter, queueIndex);
    if (channelQueue == nullptr) {
        std::cerr << "Could not create MIDI-channel automation queue\n";
        return 1;
    }
    int pointIndex = 0;
    if (channelQueue->addPoint(128, 1.0 / 15.0, pointIndex) != kResultTrue) {
        std::cerr << "Could not add MIDI-channel automation point\n";
        return 1;
    }
    data.inputParameterChanges = &automation;
    for (int i = 0; i < blockSize; ++i) {
        const int absoluteSample = 50 * blockSize + i;
        const double phase = 2.0 * 3.14159265358979323846 * frequency *
            static_cast<double>(absoluteSample) / sampleRate;
        audio[static_cast<std::size_t>(i)] =
            static_cast<Sample32>(0.25 * std::sin(phase));
    }
    events.clear();
    if (automatedProcessor.process(data) != kResultOk) {
        std::cerr << "Automation transition block failed\n";
        return 1;
    }
    data.inputParameterChanges = nullptr;
    bool sawOffsetNoteOff = false;
    for (int32 i = 0; i < events.getEventCount(); ++i) {
        Event event{};
        if (events.getEvent(i, event) == kResultTrue &&
            event.type == Event::kNoteOffEvent &&
            event.noteOff.channel == 0 &&
            event.sampleOffset == 128) {
            sawOffsetNoteOff = true;
        }
    }
    automatedProcessor.setActive(false);
    if (!sawOffsetNoteOff) {
        std::cerr << "MIDI-channel automation did not close the old note at sample 128\n";
        return 1;
    }

    std::cout << "VST3 processor MIDI event integration test passed\n";
    return 0;
}
