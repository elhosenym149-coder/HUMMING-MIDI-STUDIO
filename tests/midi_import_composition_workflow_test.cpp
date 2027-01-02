#include "core/MidiImportCompositionWorkflow.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

using namespace hms::core;

static void appendTrack(std::vector<std::uint8_t>& file,
                        const std::vector<std::uint8_t>& track) {
    const auto n = static_cast<std::uint32_t>(track.size());
    file.insert(file.end(), {'M','T','r','k',
        static_cast<std::uint8_t>(n >> 24),
        static_cast<std::uint8_t>(n >> 16),
        static_cast<std::uint8_t>(n >> 8),
        static_cast<std::uint8_t>(n)});
    file.insert(file.end(), track.begin(), track.end());
}

static std::vector<std::uint8_t> sourceMidi() {
    std::vector<std::uint8_t> file{
        'M','T','h','d',0,0,0,6,0,1,0,2,1,0xe0
    };
    const std::vector<std::uint8_t> tempo{
        0x00,0xff,0x51,0x03,0x07,0xa1,0x20,
        0x00,0xff,0x2f,0x00
    };
    const std::vector<std::uint8_t> piano{
        0x00,0xff,0x03,0x05,'P','i','a','n','o',
        0x00,0xc0,0x00,
        0x00,0x90,0x3c,0x64,
        0x83,0x60,0x80,0x3c,0x00,
        0x00,0x90,0x40,0x5a,
        0x83,0x60,0x80,0x40,0x00,
        0x00,0xff,0x2f,0x00
    };
    appendTrack(file, tempo);
    appendTrack(file, piano);
    return file;
}

static InstrumentProfile profile(const char* id, const char* name, int channel) {
    InstrumentProfile p;
    p.id = id;
    p.displayName = name;
    p.midiChannel = static_cast<std::uint8_t>(channel);
    p.lowestMidiNote = 0;
    p.highestMidiNote = 127;
    return p;
}

int main() {
    MidiImportCompositionRequest request;
    request.readerOptions.sampleRate = 48000.0;
    request.sourceTrackIndex = 1;
    request.transformToMaqam = true;
    request.transformOptions.tonicMidi = 60;
    request.transformOptions.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    request.transformOptions.lowestMidiNote = 36;
    request.transformOptions.highestMidiNote = 96;
    request.composition.sampleRate = 48000.0;
    request.composition.tempoBpm = 120.0;
    request.composition.includeLead = true;
    request.composition.includeChords = false;
    request.composition.includeCounterMelody = false;
    request.composition.includeBass = false;
    request.composition.includePercussion = false;
    request.composition.leadInstrument = profile("lead", "Lead", 0);

    std::vector<std::uint8_t> output;
    MidiImportCompositionSummary summary;
    std::string error;
    assert(MidiImportCompositionWorkflow::run(
        sourceMidi(), request, output, summary, error));
    assert(error.empty());
    assert(summary.sourceTrackIndex == 1);
    assert(summary.sourceTrackName == "Piano");
    assert(summary.sourceNoteCount == 2);
    assert(summary.transformedNoteCount == 2);
    assert(summary.composition.projection.tracks == 1);
    assert(output.size() > 32);
    assert(output[0] == 'M' && output[1] == 'T' &&
           output[2] == 'h' && output[3] == 'd');

    // Invalid track selection must not publish a MIDI file.
    request.sourceTrackIndex = 9;
    assert(!MidiImportCompositionWorkflow::run(
        sourceMidi(), request, output, summary, error));
    assert(output.empty());
    assert(!error.empty());

    // Target-alignment mode requires an explicit target phrase.
    request.sourceTrackIndex = 1;
    request.transformOptions.alignFirstNoteToTargetMelody = true;
    request.targetMelody.clear();
    assert(!MidiImportCompositionWorkflow::run(
        sourceMidi(), request, output, summary, error));
    assert(output.empty());
    return 0;
}
