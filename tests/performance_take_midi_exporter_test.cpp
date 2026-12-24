#include "core/PerformanceTakeMidiExporter.h"
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using namespace hms::core;
static bool contains(const std::vector<std::uint8_t>& b,
                     std::initializer_list<std::uint8_t> n) {
    if (n.size() > b.size()) return false;
    for (std::size_t i=0; i+n.size()<=b.size(); ++i) {
        std::size_t j=0; for (auto v:n) { if (b[i+j]!=v) break; ++j; }
        if (j==n.size()) return true;
    }
    return false;
}
int main() {
    PreRecordSessionResult result;
    result.config.tempoBpm=98.0;
    InstrumentProfile oud;
    oud.id="oud-lead"; oud.displayName="Oud Lead";
    oud.lowestMidiNote=24; oud.highestMidiNote=100;
    oud.midiChannel=2; oud.pitchBendRangeSemitones=2;
    result.config.instruments.push_back(oud);
    result.refinedTake.name="Captured Oud";
    result.refinedTake.sampleRate=48000.0;
    PerformanceEvent note;
    note.kind=EventKind::Note; note.samplePosition=0;
    note.durationSamples=48000; note.pitchCents=6050.0;
    note.velocity=104; note.confidence=0.98;
    assert(result.refinedTake.append(note));
    PerformanceEvent pitch;
    pitch.kind=EventKind::Pitch; pitch.samplePosition=12000;
    pitch.pitchCents=6075.0; pitch.confidence=0.96;
    assert(result.refinedTake.append(pitch));
    PerformanceEvent dynamics;
    dynamics.kind=EventKind::Dynamics; dynamics.samplePosition=18000;
    dynamics.value=0.75; dynamics.confidence=0.9;
    assert(result.refinedTake.append(dynamics));
    std::vector<std::uint8_t> midi;
    StandardMidiFileSummary summary;
    assert(PerformanceTakeMidiExporter::encode(result,midi,summary));
    assert(midi.size()>40 && midi[0]=='M' && midi[1]=='T' && midi[2]=='h' && midi[3]=='d');
    assert(midi[8]==0 && midi[9]==1 && midi[10]==0 && midi[11]==2);
    assert(summary.tracks==2 && summary.notes==1);
    assert(summary.pitchBends==1 && summary.controlChanges>=1);
    assert(contains(midi,{'O','u','d',' ','L','e','a','d'}));
    assert(contains(midi,{0x92,61,104}));
    assert(contains(midi,{0xe2}));
    assert(contains(midi,{0xff,0x51,0x03}));

    const auto destination = std::filesystem::temp_directory_path() / "hms-export-test.mid";
    assert(PerformanceTakeMidiExporter::writeFileAtomically(destination,midi));
    std::ifstream input(destination,std::ios::binary);
    std::vector<std::uint8_t> written((std::istreambuf_iterator<char>(input)),{});
    assert(written==midi);
    auto replacement=midi;
    replacement.push_back(0x7f);
    assert(PerformanceTakeMidiExporter::writeFileAtomically(destination,replacement));
    std::ifstream replaced(destination,std::ios::binary);
    std::vector<std::uint8_t> writtenAgain((std::istreambuf_iterator<char>(replaced)),{});
    assert(writtenAgain==replacement);
    std::error_code ignored;
    std::filesystem::remove(destination,ignored);


    // Multi-track arrangement export is a separate API from first-release
    // lead-only Take export. Each generated role becomes its own SMF track.
    auto makeProfile = [](const char* id, int low, int high, int channel) {
        InstrumentProfile p;
        p.id = id; p.displayName = id; p.lowestMidiNote = low;
        p.highestMidiNote = high; p.midiChannel = static_cast<std::uint8_t>(channel);
        return p;
    };
    std::vector<ArrangementSourceNote> source{{0, 22050, 72, 100, 0, 0.98},
                                               {22050, 22050, 74, 96, 0, 0.97}};
    ArrangementHarmonySegment harmonyA{0, 22050, 48, {0, 4, 7}};
    ArrangementHarmonySegment harmonyB{22050, 22050, 53, {0, 4, 7}};
    TrackPlan leadPlan; leadPlan.role = TrackRole::Lead;
    leadPlan.instrument = makeProfile("Lead Voice", 48, 96, 0);
    TrackPlan bassPlan; bassPlan.role = TrackRole::Bass;
    bassPlan.instrument = makeProfile("Bass", 28, 55, 1);
    bassPlan.harmony = {harmonyA, harmonyB};
    bassPlan.bassOctaveOffset = -12;
    TrackPlan drumPlan; drumPlan.role = TrackRole::Percussion;
    drumPlan.instrument = makeProfile("Drum Kit", 35, 81, 9);
    drumPlan.rhythmPattern = {{0, 1000, 36, 100}, {11025, 1000, 38, 85}};
    std::vector<ArrangementTrack> arrangement;
    ArrangementSummary arrangementSummary;
    assert(MultiInstrumentArrangementEngine::render(source,
        {leadPlan, bassPlan, drumPlan}, arrangement, arrangementSummary));
    std::vector<std::uint8_t> arrangedMidi;
    StandardMidiFileSummary arrangedSummary;
    assert(PerformanceTakeMidiExporter::encodeArrangement(arrangement, 44100.0,
        98.0, arrangedMidi, arrangedSummary));
    assert(arrangedSummary.tracks == 4); // tempo map + three instrument tracks
    assert(arrangedSummary.notes == 6);  // two lead + two bass + two drum notes
    assert(contains(arrangedMidi, {'L','e','a','d',' ','V','o','i','c','e'}));
    assert(contains(arrangedMidi, {'B','a','s','s'}));
    assert(contains(arrangedMidi, {'D','r','u','m',' ','K','i','t'}));
    assert(arrangedMidi[8] == 0 && arrangedMidi[9] == 1);
    auto unchangedArrangementMidi = arrangedMidi;
    assert(!PerformanceTakeMidiExporter::encodeArrangement({}, 44100.0,
        98.0, arrangedMidi, arrangedSummary));
    assert(arrangedMidi == unchangedArrangementMidi);

    auto unchanged=midi;
    result.refinedTake.events.clear();
    assert(!PerformanceTakeMidiExporter::encode(result,midi,summary));
    assert(midi==unchanged);
    assert(!PerformanceTakeMidiExporter::writeFileAtomically({},midi));
    return 0;
}
