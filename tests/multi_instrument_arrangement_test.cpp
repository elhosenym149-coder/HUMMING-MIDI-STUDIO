#include "core/MultiInstrumentArrangementEngine.h"
#include <cassert>
#include <vector>

using namespace hms::core;

static InstrumentProfile profile(const char* id, int low, int high, int channel) {
    InstrumentProfile p;
    p.id = id; p.displayName = id; p.lowestMidiNote = low;
    p.highestMidiNote = high; p.midiChannel = static_cast<std::uint8_t>(channel);
    return p;
}

int main() {
    std::vector<ArrangementSourceNote> source{{0, 44100, 60, 100, 0, 0.95},
                                               {44100, 22050, 62, 90, 0, 0.9}};
    TrackPlan lead; lead.role = TrackRole::Lead; lead.instrument = profile("lead", 48, 84, 0);
    lead.chordIntervals.clear(); lead.arpeggioStepSamples = 0;
    TrackPlan bass; bass.role = TrackRole::Bass; bass.instrument = profile("bass", 28, 55, 1);
    bass.chordIntervals.clear(); bass.arpeggioStepSamples = 0;
    TrackPlan arp; arp.role = TrackRole::Arpeggio; arp.instrument = profile("keys", 48, 96, 2);
    arp.chordIntervals = {0, 4, 7}; arp.arpeggioStepSamples = 5000;
    std::vector<ArrangementTrack> tracks;
    ArrangementSummary summary;
    assert(MultiInstrumentArrangementEngine::render(source, {lead, bass, arp}, tracks, summary));
    assert(tracks.size() == 3);
    assert(tracks[0].events.size() == 2 && tracks[0].events[0].pitchCents == 6000.0);
    assert(tracks[0].events[0].channel == 0);
    assert(tracks[1].events.size() == 2 && tracks[1].events[0].pitchCents == 3600.0);
    assert(tracks[1].events[0].channel == 1);
    assert(tracks[2].events.size() == 6);
    assert(tracks[2].events[1].samplePosition == 5000);
    assert(summary.generatedNotes == 10);
    assert(summary.sourceNotes == 2);

    TrackPlan outOfRange; outOfRange.role = TrackRole::Bass;
    outOfRange.instrument = profile("tiny", 40, 50, 3);
    assert(MultiInstrumentArrangementEngine::render(source, {outOfRange}, tracks, summary));
    assert(summary.rejectedOutOfRange == 2 && tracks[0].events.empty());

    TrackPlan invalidArpeggio = arp; invalidArpeggio.arpeggioStepSamples = 0;
    assert(!MultiInstrumentArrangementEngine::render(source, {invalidArpeggio}, tracks, summary));

    source[0].durationSamples = 0;
    assert(!MultiInstrumentArrangementEngine::render(source, {lead}, tracks, summary));
    return 0;
}
