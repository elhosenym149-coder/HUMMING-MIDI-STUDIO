#pragma once

#include "core/MultiInstrumentArrangementEngine.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace hms::core {

struct MidiTempoEvent {
    std::uint64_t tick{0};
    std::uint32_t microsecondsPerQuarter{500000};
};

struct MidiMeterEvent {
    std::uint64_t tick{0};
    std::uint8_t numerator{4};
    std::uint8_t denominator{4};
};

struct ImportedMidiNote {
    ArrangementSourceNote note;
    std::uint8_t channel{0};
    std::uint64_t startTick{0};
    std::uint64_t endTick{0};
};

struct ImportedMidiPitchBend {
    std::uint64_t tick{0};
    std::uint8_t channel{0};
    std::uint16_t value14{8192};
};

struct ImportedMidiTrack {
    std::string name;
    std::vector<ImportedMidiNote> notes;
    std::vector<std::uint8_t> channels;
    // Channel/program pairs, represented as (channel, zero-based GM program).
    std::vector<std::pair<std::uint8_t, std::uint8_t>> programs;
    std::vector<ImportedMidiPitchBend> pitchBends;
};

struct StandardMidiFileDocument {
    std::uint16_t format{0};
    std::uint16_t ticksPerQuarter{480};
    std::vector<MidiTempoEvent> tempoMap;
    std::vector<MidiMeterEvent> meterMap;
    std::vector<ImportedMidiTrack> tracks;
    std::vector<std::string> warnings;
};

struct StandardMidiFileReaderOptions {
    double sampleRate{48000.0};
    std::uint32_t maximumTracks{256};
    std::uint32_t maximumNotesPerTrack{2'000'000};
    std::uint64_t maximumFileBytes{64ULL * 1024ULL * 1024ULL};
};

class StandardMidiFileReader {
public:
    // Parses an in-memory SMF Type 0/1 document. No disk access is performed.
    // Unsupported SMPTE timing, malformed chunks and resource-limit violations
    // fail transactionally without publishing a partial document.
    static bool decode(const std::vector<std::uint8_t>& bytes,
                       const StandardMidiFileReaderOptions& options,
                       StandardMidiFileDocument& output,
                       std::string& error);
};

} // namespace hms::core
