#include "core/MidiImportCompositionWorkflow.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

namespace {
using namespace hms::core;

struct CliOptions {
    std::filesystem::path input;
    std::filesystem::path output;
    std::size_t track{0};
    std::string maqam{"rast"};
    std::string tonic{"C"};
    std::string groove{"maqsum"};
    double tempo{0.0};
    std::uint32_t bars{4};
    bool listTracks{false};
    bool transform{true};
    bool chords{true};
    bool counter{true};
    bool bass{true};
    bool percussion{true};
};

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}

bool parseInt(const std::string& text, int& value) {
    try {
        std::size_t used = 0;
        const int parsed = std::stoi(text, &used);
        if (used != text.size()) return false;
        value = parsed;
        return true;
    } catch (...) { return false; }
}

bool parseDouble(const std::string& text, double& value) {
    try {
        std::size_t used = 0;
        const double parsed = std::stod(text, &used);
        if (used != text.size() || !std::isfinite(parsed)) return false;
        value = parsed;
        return true;
    } catch (...) { return false; }
}

void printUsage() {
    std::cout
        << "HMS MIDI Composer (experimental offline CLI)\n"
        << "Usage: hms-midi-compose --input source.mid (--list-tracks | --output result.mid [options])\n\n"
        << "Options:\n"
        << "  --list-tracks         Show track indices, names and note counts\n"
        << "  --track N             Explicit source MIDI track index (default 0)\n"
        << "  --maqam NAME          rast, bayati, hijaz, nahawand, saba, sikah, kurd, ajam\n"
        << "  --tonic NOTE          C, C#, D, D#, E, F, F#, G, G#, A, A#, B\n"
        << "  --tempo BPM           Override source tempo (default: use source tempo)\n"
        << "  --groove NAME         maqsum, saidi, malfuf, wahda, pop\n"
        << "  --bars N              Percussion bars (default 4)\n"
        << "  --no-transform        Keep source pitches without maqam mapping\n"
        << "  --no-chords           Disable chord lane\n"
        << "  --no-counter          Disable independent counter-melody\n"
        << "  --no-bass             Disable bass lane\n"
        << "  --no-percussion       Disable percussion lane\n";
}

bool parseArgs(int argc, char** argv, CliOptions& options) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) return {};
            return argv[++i];
        };
        if (arg == "--help" || arg == "-h") return false;
        if (arg == "--input") options.input = next();
        else if (arg == "--output") options.output = next();
        else if (arg == "--track") {
            int parsed = -1;
            if (!parseInt(next(), parsed) || parsed < 0) return false;
            options.track = static_cast<std::size_t>(parsed);
        } else if (arg == "--maqam") options.maqam = lower(next());
        else if (arg == "--tonic") options.tonic = next();
        else if (arg == "--groove") options.groove = lower(next());
        else if (arg == "--tempo") {
            if (!parseDouble(next(), options.tempo) ||
                options.tempo < 20.0 || options.tempo > 300.0) return false;
        } else if (arg == "--bars") {
            int parsed = 0;
            if (!parseInt(next(), parsed) || parsed < 1 || parsed > 256) return false;
            options.bars = static_cast<std::uint32_t>(parsed);
        } else if (arg == "--no-transform") options.transform = false;
        else if (arg == "--no-chords") options.chords = false;
        else if (arg == "--no-counter") options.counter = false;
        else if (arg == "--no-bass") options.bass = false;
        else if (arg == "--no-percussion") options.percussion = false;
        else return false;
    }
    return !options.input.empty() && (options.listTracks || !options.output.empty());
}

bool maqamDegrees(const std::string& name, std::vector<int>& degrees) {
    if (name == "rast") degrees = {0, 200, 350, 500, 700, 900, 1050};
    else if (name == "bayati") degrees = {0, 150, 300, 500, 700, 850, 1000};
    else if (name == "hijaz") degrees = {0, 100, 400, 500, 700, 800, 1100};
    else if (name == "nahawand") degrees = {0, 200, 300, 500, 700, 800, 1100};
    else if (name == "saba") degrees = {0, 150, 300, 450, 700, 800, 1000};
    else if (name == "sikah") degrees = {0, 150, 350, 550, 650, 850, 1050};
    else if (name == "kurd") degrees = {0, 100, 300, 500, 700, 800, 1000};
    else if (name == "ajam") degrees = {0, 200, 400, 500, 700, 900, 1100};
    else return false;
    return true;
}

int tonicPitchClass(const std::string& tonic) {
    static const char* names[] = {
        "C","C#","D","D#","E","F","F#","G","G#","A","A#","B"
    };
    for (int i = 0; i < 12; ++i)
        if (tonic == names[i]) return i;
    return -1;
}

bool groovePreset(const std::string& name, GroovePreset& groove) {
    if (name == "maqsum") groove = GroovePreset::Maqsum4_4;
    else if (name == "saidi") groove = GroovePreset::Saidi4_4;
    else if (name == "malfuf") groove = GroovePreset::Malfuf2_4;
    else if (name == "wahda") groove = GroovePreset::Wahda4_4;
    else if (name == "pop") groove = GroovePreset::StraightPop4_4;
    else return false;
    return true;
}

InstrumentProfile makeProfile(const char* id, const char* name,
                              std::uint8_t channel, int low, int high) {
    InstrumentProfile profile;
    profile.id = id;
    profile.displayName = name;
    profile.midiChannel = channel;
    profile.lowestMidiNote = low;
    profile.highestMidiNote = high;
    profile.pitchBendRangeSemitones = 2;
    return profile;
}

bool readFile(const std::filesystem::path& path, std::vector<std::uint8_t>& bytes) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec || size < 14 || size > 64ULL * 1024ULL * 1024ULL) return false;
    std::ifstream stream(path, std::ios::binary);
    if (!stream) return false;
    bytes.assign(std::istreambuf_iterator<char>(stream), {});
    return bytes.size() == size;
}

bool writeNewFile(const std::filesystem::path& path,
                  const std::vector<std::uint8_t>& bytes) {
    std::error_code ec;
    if (std::filesystem::exists(path, ec) || ec) return false;
    auto temporary = path;
    temporary += ".hms-tmp";
    if (std::filesystem::exists(temporary, ec) || ec) return false;
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) return false;
        stream.write(reinterpret_cast<const char*>(bytes.data()),
                     static_cast<std::streamsize>(bytes.size()));
        stream.flush();
        if (!stream) {
            stream.close();
            std::filesystem::remove(temporary, ec);
            return false;
        }
    }
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        std::filesystem::remove(temporary, ec);
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    CliOptions cli;
    if (!parseArgs(argc, argv, cli)) {
        printUsage();
        return argc > 1 && std::string(argv[1]) == "--help" ? 0 : 2;
    }

    std::vector<std::uint8_t> sourceBytes;
    if (!readFile(cli.input, sourceBytes)) {
        std::cerr << "Cannot read input MIDI (must be 14 bytes to 64 MiB).\n";
        return 2;
    }

    StandardMidiFileReaderOptions readerOptions;
    readerOptions.sampleRate = 48000.0;
    StandardMidiFileDocument sourceDocument;
    std::string error;
    if (!StandardMidiFileReader::decode(
            sourceBytes, readerOptions, sourceDocument, error)) {
        std::cerr << "MIDI import failed: " << error << "\n";
        return 2;
    }
    if (cli.listTracks) {
        std::cout << "MIDI tracks (zero-based indices):\n";
        for (std::size_t i = 0; i < sourceDocument.tracks.size(); ++i) {
            const auto& track = sourceDocument.tracks[i];
            std::cout << "  [" << i << "] "
                      << (track.name.empty() ? "(unnamed)" : track.name)
                      << " | notes: " << track.notes.size() << " | channels:";
            for (const auto channel : track.channels)
                std::cout << " " << static_cast<int>(channel + 1);
            std::cout << " | programs:";
            for (const auto& program : track.programs)
                std::cout << " ch" << static_cast<int>(program.first + 1)
                          << "=" << static_cast<int>(program.second);
            std::cout << "\n";
        }
        return 0;
    }
    if (cli.track >= sourceDocument.tracks.size()) {
        std::cerr << "Selected track index does not exist. Available tracks: "
                  << sourceDocument.tracks.size() << "\n";
        return 2;
    }

    std::vector<int> degrees;
    if (!maqamDegrees(cli.maqam, degrees)) {
        std::cerr << "Unknown maqam: " << cli.maqam << "\n";
        return 2;
    }
    const int tonic = tonicPitchClass(cli.tonic);
    if (tonic < 0) {
        std::cerr << "Unknown tonic: " << cli.tonic << "\n";
        return 2;
    }
    GroovePreset groove{};
    if (!groovePreset(cli.groove, groove)) {
        std::cerr << "Unknown groove: " << cli.groove << "\n";
        return 2;
    }

    double tempo = cli.tempo;
    if (tempo <= 0.0) {
        const auto micros = sourceDocument.tempoMap.empty()
            ? 500000u : sourceDocument.tempoMap.front().microsecondsPerQuarter;
        tempo = micros > 0 ? 60000000.0 / micros : 120.0;
    }

    MidiImportCompositionRequest request;
    request.readerOptions = readerOptions;
    request.sourceTrackIndex = cli.track;
    request.transformToMaqam = cli.transform;
    request.transformOptions.tonicMidi = 60 + tonic;
    request.transformOptions.scaleDegreesCents = degrees;
    request.transformOptions.lowestMidiNote = 24;
    request.transformOptions.highestMidiNote = 108;
    request.composition.sampleRate = 48000.0;
    request.composition.tempoBpm = tempo;
    request.composition.percussionBars = cli.bars;
    request.composition.includeLead = true;
    request.composition.includeChords = cli.chords;
    request.composition.includeCounterMelody = cli.counter;
    request.composition.includeBass = cli.bass;
    request.composition.includePercussion = cli.percussion;
    request.composition.leadInstrument = makeProfile("lead", "Lead", 0, 24, 108);
    request.composition.chordInstrument = makeProfile("chords", "Piano Chords", 1, 24, 108);
    request.composition.counterInstrument = makeProfile("counter", "Counter Melody", 2, 24, 108);
    request.composition.bassInstrument = makeProfile("bass", "Bass", 3, 0, 72);
    request.composition.percussionInstrument = makeProfile("percussion", "Percussion", 9, 0, 127);
    request.composition.groove = groove;
    request.composition.harmonyOptions.tonicMidi = 60 + tonic;
    request.composition.harmonyOptions.scaleDegreesCents = degrees;
    request.composition.harmonyOptions.chordWindowSamples =
        static_cast<std::int64_t>(std::llround(48000.0 * 60.0 / tempo * 2.0));
    request.composition.harmonyOptions.lowestRootMidi = 36;
    request.composition.harmonyOptions.highestRootMidi = 72;
    request.composition.counterOptions.tonicMidi = 60 + tonic;
    request.composition.counterOptions.scaleDegreesCents = degrees;
    request.composition.counterOptions.lowestMidiNote = 36;
    request.composition.counterOptions.highestMidiNote = 96;
    request.composition.counterOptions.maximumCounterLeapCents = 1200;
    request.composition.counterOptions.densityPermille = 900;

    std::vector<std::uint8_t> outputBytes;
    MidiImportCompositionSummary summary;
    if (!MidiImportCompositionWorkflow::run(
            sourceBytes, request, outputBytes, summary, error)) {
        std::cerr << "Composition failed: " << error << "\n";
        return 3;
    }
    if (!writeNewFile(cli.output, outputBytes)) {
        std::cerr << "Cannot create output file (existing files are never overwritten).\n";
        return 4;
    }

    std::cout << "Created " << cli.output.string() << "\n"
              << "Source track: " << summary.sourceTrackName
              << " (#" << summary.sourceTrackIndex << ")\n"
              << "Notes imported: " << summary.sourceNoteCount
              << ", notes transformed: " << summary.transformedNoteCount << "\n"
              << "MIDI tracks: " << summary.composition.midi.tracks
              << ", notes: " << summary.composition.midi.notes << "\n"
              << "Maqam: " << cli.maqam << " / " << cli.tonic
              << ", tempo: " << tempo << " BPM\n";
    for (const auto& warning : summary.warnings)
        std::cout << "Warning: " << warning << "\n";
    return 0;
}
