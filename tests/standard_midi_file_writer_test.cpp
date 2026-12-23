#include "core/StandardMidiFileWriter.h"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace hms::core;

static bool contains(const std::vector<std::uint8_t>& bytes,
                     std::initializer_list<std::uint8_t> needle) {
    if (needle.size() > bytes.size()) return false;
    for (std::size_t i = 0; i + needle.size() <= bytes.size(); ++i) {
        std::size_t j = 0;
        for (auto value : needle) {
            if (bytes[i + j] != value) break;
            ++j;
        }
        if (j == needle.size()) return true;
    }
    return false;
}

int main() {
    TrackMidiProjection lead;
    lead.instrumentId = "lead";
    lead.instrumentName = "Lead Oud";
    lead.channel = 0;
    lead.pitchBendRangeSemitones = 2;
    lead.events = {
        {MidiProjectionKind::NoteOn, 0, 0, 60, 100, 0.99},
        {MidiProjectionKind::PitchBend, 12000, 0, 0, 10240, 0.95},
        {MidiProjectionKind::ControlChange, 12000, 0, 11, 90, 0.95},
        {MidiProjectionKind::NoteOff, 48000, 0, 60, 0, 0.99}
    };
    TrackMidiProjection bass;
    bass.instrumentId = "bass";
    bass.instrumentName = "Bass";
    bass.channel = 1;
    bass.pitchBendRangeSemitones = 12;
    bass.events = {
        {MidiProjectionKind::NoteOn, 0, 1, 36, 110, 0.9},
        {MidiProjectionKind::NoteOff, 48000, 1, 36, 0, 0.9}
    };

    StandardMidiFileOptions options;
    options.sampleRate = 48000.0;
    options.tempoBpm = 120.0;
    options.ticksPerQuarter = 480;
    std::vector<std::uint8_t> bytes;
    StandardMidiFileSummary summary;
    assert(StandardMidiFileWriter::encode({lead, bass}, options, bytes, summary));
    assert(bytes.size() > 40);
    assert(bytes[0] == 'M' && bytes[1] == 'T' && bytes[2] == 'h' && bytes[3] == 'd');
    assert(bytes[8] == 0 && bytes[9] == 1); // Format 1.
    assert(bytes[10] == 0 && bytes[11] == 3); // Tempo + two instrument tracks.
    assert(bytes[12] == 1 && bytes[13] == 0xe0); // 480 PPQ.
    assert(summary.tracks == 3 && summary.notes == 2);
    assert(summary.pitchBends == 1 && summary.controlChanges == 1);
    assert(summary.durationTicks == 960);
    assert(contains(bytes, {'M','T','r','k'}));
    assert(contains(bytes, {'L','e','a','d',' ','O','u','d'}));
    assert(contains(bytes, {'B','a','s','s'}));
    assert(contains(bytes, {0xff, 0x51, 0x03, 0x07, 0xa1, 0x20})); // 500000 us/qn.
    assert(contains(bytes, {0x90, 60, 100}));
    assert(contains(bytes, {0x91, 36, 110}));
    assert(contains(bytes, {0xe0, 0x00, 0x50})); // 10240 -> LSB/MSB.
    assert(contains(bytes, {0xb0, 101, 0, 0, 0xb0, 100, 0}));

    auto invalid = lead;
    invalid.events[0].data2 = 128;
    auto unchanged = bytes;
    auto unchangedSummary = summary;
    assert(!StandardMidiFileWriter::encode({invalid}, options, bytes, summary));
    assert(bytes == unchanged && summary.tracks == unchangedSummary.tracks);

    options.tempoBpm = 0.0;
    assert(!StandardMidiFileWriter::encode({lead}, options, bytes, summary));
    return 0;
}
