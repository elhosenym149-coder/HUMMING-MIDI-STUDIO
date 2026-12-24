#include "core/PerformanceTakeMidiExportWorker.h"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

using namespace hms::core;

static PreRecordSessionResult makeTake() {
    PreRecordSessionResult take;
    take.config.tempoBpm = 110.0;
    InstrumentProfile oud;
    oud.id = "oud-lead";
    oud.displayName = "Oud Lead";
    oud.lowestMidiNote = 24;
    oud.highestMidiNote = 100;
    oud.midiChannel = 2;
    oud.pitchBendRangeSemitones = 2;
    take.config.instruments.push_back(oud);
    take.refinedTake.name = "Worker Export";
    take.refinedTake.sampleRate = 48000.0;
    PerformanceEvent note;
    note.kind = EventKind::Note;
    note.samplePosition = 0;
    note.durationSamples = 24000;
    note.pitchCents = 6050.0;
    note.velocity = 96;
    note.confidence = 0.98;
    assert(take.refinedTake.append(note));
    return take;
}

int main() {
    const auto dir = std::filesystem::temp_directory_path();
    const auto destination = dir / "hms-async-export-test.mid";
    std::error_code ignored;
    std::filesystem::remove(destination, ignored);

    PerformanceTakeMidiExportWorker worker;
    assert(worker.start(makeTake(), destination));
    assert(!worker.start(makeTake(), destination));
    const auto result = worker.wait();
    assert(result);
    const auto snapshot = worker.poll();
    assert(snapshot.state == MidiExportState::Succeeded);
    assert(snapshot.error == MidiExportError::None);
    assert(snapshot.summary.notes == 1);
    assert(snapshot.summary.tracks == 2);

    std::ifstream input(destination, std::ios::binary);
    const std::vector<unsigned char> bytes(
        (std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    assert(bytes.size() > 40);
    assert(bytes[0] == 'M' && bytes[1] == 'T' && bytes[2] == 'h' && bytes[3] == 'd');

    // Multi-lane export uses the same worker and produces independent tracks.
    InstrumentProfile lead;
    lead.id = "lead"; lead.displayName = "Lead";
    lead.lowestMidiNote = 24; lead.highestMidiNote = 100;
    lead.midiChannel = 0;
    InstrumentProfile bass;
    bass.id = "bass"; bass.displayName = "Bass";
    bass.lowestMidiNote = 24; bass.highestMidiNote = 70;
    bass.midiChannel = 1;
    ArrangementTrack leadTrack;
    leadTrack.role = TrackRole::Lead;
    leadTrack.instrument = lead;
    PerformanceEvent leadNote;
    leadNote.kind = EventKind::Note; leadNote.samplePosition = 0;
    leadNote.durationSamples = 12000; leadNote.pitchCents = 6700.0;
    leadNote.velocity = 100; leadNote.confidence = 0.99;
    leadTrack.events.push_back(leadNote);
    ArrangementTrack bassTrack;
    bassTrack.role = TrackRole::Bass;
    bassTrack.instrument = bass;
    PerformanceEvent bassNote = leadNote;
    bassNote.pitchCents = 4300.0;
    bassNote.samplePosition = 12000;
    bassTrack.events.push_back(bassNote);

    const auto arrangementDestination = dir / "hms-async-arrangement-test.mid";
    std::filesystem::remove(arrangementDestination, ignored);
    assert(worker.startArrangement({leadTrack, bassTrack}, 48000.0,
        110.0, arrangementDestination));
    assert(worker.wait());
    const auto arrangementSnapshot = worker.poll();
    assert(arrangementSnapshot.state == MidiExportState::Succeeded);
    assert(arrangementSnapshot.summary.tracks == 3); // tempo + two lanes
    assert(arrangementSnapshot.summary.notes == 2);
    std::ifstream arrangementInput(arrangementDestination, std::ios::binary);
    const std::vector<unsigned char> arrangementBytes(
        (std::istreambuf_iterator<char>(arrangementInput)),
        std::istreambuf_iterator<char>());
    assert(arrangementBytes.size() > 80);
    assert(arrangementBytes[0] == 'M' && arrangementBytes[1] == 'T' &&
        arrangementBytes[2] == 'h' && arrangementBytes[3] == 'd');
    assert(arrangementBytes[8] == 0 && arrangementBytes[9] == 1);
    assert(arrangementBytes[10] == 0 && arrangementBytes[11] == 3);

    // Invalid generated lanes must fail on the worker and preserve an existing file.
    {
        std::ofstream sentinel(arrangementDestination, std::ios::binary | std::ios::trunc);
        sentinel << "KEEP";
    }
    ArrangementTrack invalidLane;
    assert(worker.startArrangement({invalidLane}, 48000.0, 110.0,
        arrangementDestination));
    assert(!worker.wait());
    const auto invalidArrangement = worker.poll();
    assert(invalidArrangement.state == MidiExportState::Failed);
    assert(invalidArrangement.error == MidiExportError::EncodeFailed);
    std::ifstream preservedInput(arrangementDestination, std::ios::binary);
    const std::string preserved((std::istreambuf_iterator<char>(preservedInput)),
        std::istreambuf_iterator<char>());
    assert(preserved == "KEEP");

    auto invalid = makeTake();
    invalid.refinedTake.events.clear();
    assert(worker.start(std::move(invalid), destination));
    assert(!worker.wait());
    const auto failed = worker.poll();
    assert(failed.state == MidiExportState::Failed);
    assert(failed.error == MidiExportError::EncodeFailed);

    std::filesystem::remove(destination, ignored);
    assert(!worker.start(makeTake(), {}));
    return 0;
}
