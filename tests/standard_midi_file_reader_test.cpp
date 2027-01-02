#include "core/StandardMidiFileReader.h"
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
    file.insert(file.end(), {'M','T','r','k'});
    const auto n = static_cast<std::uint32_t>(track.size());
    file.push_back(static_cast<std::uint8_t>(n >> 24));
    file.push_back(static_cast<std::uint8_t>(n >> 16));
    file.push_back(static_cast<std::uint8_t>(n >> 8));
    file.push_back(static_cast<std::uint8_t>(n));
    file.insert(file.end(), track.begin(), track.end());
}

static std::vector<std::uint8_t> makeMidi() {
    std::vector<std::uint8_t> file{
        'M','T','h','d', 0,0,0,6, 0,1, 0,2, 1,0xe0
    };
    const std::vector<std::uint8_t> tempoTrack{
        0x00,0xff,0x03,0x05,'T','e','m','p','o',
        0x00,0xff,0x51,0x03,0x07,0xa1,0x20,
        0x00,0xff,0x58,0x04,0x04,0x02,0x18,0x08,
        0x83,0x60,0xff,0x51,0x03,0x0f,0x42,0x40,
        0x00,0xff,0x2f,0x00
    };
    const std::vector<std::uint8_t> musicTrack{
        0x00,0xff,0x03,0x05,'P','i','a','n','o',
        0x00,0xc0,0x00,
        0x00,0x90,0x3c,0x64,
        0x83,0x60,0x80,0x3c,0x00,
        0x00,0x90,0x40,0x5a,
        0x83,0x60,0x80,0x40,0x00,
        0x00,0xe0,0x00,0x40,
        0x00,0xff,0x2f,0x00
    };
    appendTrack(file, tempoTrack);
    appendTrack(file, musicTrack);
    return file;
}

int main() {
    StandardMidiFileReaderOptions options;
    options.sampleRate = 48000.0;
    StandardMidiFileDocument document;
    std::string error;
    const auto bytes = makeMidi();
    assert(StandardMidiFileReader::decode(bytes, options, document, error));
    assert(error.empty());
    assert(document.format == 1);
    assert(document.ticksPerQuarter == 480);
    assert(document.tracks.size() == 2);
    assert(document.tempoMap.size() == 2);
    assert(document.tempoMap[0].tick == 0);
    assert(document.tempoMap[0].microsecondsPerQuarter == 500000);
    assert(document.tempoMap[1].tick == 480);
    assert(document.tempoMap[1].microsecondsPerQuarter == 1000000);
    assert(document.meterMap.size() == 1);
    assert(document.meterMap[0].numerator == 4);
    assert(document.meterMap[0].denominator == 4);

    const auto& piano = document.tracks[1];
    assert(piano.name == "Piano");
    assert(piano.channels.size() == 1 && piano.channels[0] == 0);
    assert(piano.programs.size() == 1);
    assert(piano.programs[0].first == 0 && piano.programs[0].second == 0);
    assert(piano.notes.size() == 2);
    assert(piano.notes[0].note.midiNote == 60);
    assert(piano.notes[0].note.samplePosition == 0);
    assert(piano.notes[0].note.durationSamples == 24000);
    assert(piano.notes[1].note.midiNote == 64);
    assert(piano.notes[1].note.samplePosition == 24000);
    assert(piano.notes[1].note.durationSamples == 48000);
    assert(piano.pitchBends.size() == 1);
    assert(piano.pitchBends[0].value14 == 8192);
    assert(!document.warnings.empty());

    // Type 0 must contain exactly one track.
    auto badFormatZero = bytes;
    badFormatZero[9] = 0;
    assert(!StandardMidiFileReader::decode(
        badFormatZero, options, document, error));
    assert(document.tracks.empty());

    // SMPTE division is not accepted by this PPQN-only reader.
    auto badSmpte = bytes;
    badSmpte[12] = 0xe7;
    badSmpte[13] = 0x28;
    assert(!StandardMidiFileReader::decode(badSmpte, options, document, error));

    // Truncated chunks and data without a valid running status fail safely.
    auto truncated = bytes;
    truncated.pop_back();
    assert(!StandardMidiFileReader::decode(truncated, options, document, error));

    std::vector<std::uint8_t> invalidRunning{
        'M','T','h','d',0,0,0,6,0,0,0,1,1,0xe0,
        'M','T','r','k',0,0,0,7,
        0x00,0x3c,0x64,0x00,0xff,0x2f,0x00
    };
    assert(!StandardMidiFileReader::decode(
        invalidRunning, options, document, error));

    // File size is bounded before parsing.
    auto limited = options;
    limited.maximumFileBytes = 16;
    assert(!StandardMidiFileReader::decode(bytes, limited, document, error));
    return 0;
}
