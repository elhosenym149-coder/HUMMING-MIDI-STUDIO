#include "core/MultiTrackMidiProjector.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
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

    std::vector<TrackMidiProjection> midiTracks;
    MultiTrackMidiProjectionSummary midiSummary;
    assert(MultiTrackMidiProjector::project(tracks, 44100.0, midiTracks, midiSummary));
    assert(midiTracks.size() == 3 && midiSummary.tracks == 3);
    assert(midiSummary.notes == 10);
    assert(midiTracks[0].instrumentId == "lead" && midiTracks[0].channel == 0);
    assert(midiTracks[0].events.size() == 4);
    assert(midiTracks[1].instrumentId == "bass" && midiTracks[1].channel == 1);
    assert(midiTracks[1].events[0].data1 == 36);
    assert(midiTracks[2].role == TrackRole::Arpeggio && midiTracks[2].events.size() == 12);

    std::vector<ArrangementSourceNote> drumSource{{0, 22050, 36, 100, 0, 0.95}};
    TrackPlan percussion; percussion.role = TrackRole::Percussion;
    percussion.instrument = profile("darbuka", 35, 81, 9);
    percussion.chordIntervals.clear(); percussion.arpeggioStepSamples = 0;
    assert(MultiInstrumentArrangementEngine::render(drumSource, {percussion}, tracks, summary));
    assert(MultiTrackMidiProjector::project(tracks, 44100.0, midiTracks, midiSummary));
    assert(midiTracks.size() == 1 && midiTracks[0].summary.notes == 1);
    assert(midiTracks[0].events.size() == 2);
    assert(midiTracks[0].events[0].data1 == 36 && midiTracks[0].events[0].channel == 9);

    TrackPlan octaveTrack; octaveTrack.role = TrackRole::Lead;
    octaveTrack.instrument = profile("octave-test", 72, 84, 4);
    octaveTrack.instrument.octaveTranspose = 1;
    octaveTrack.chordIntervals.clear(); octaveTrack.arpeggioStepSamples = 0;
    std::vector<ArrangementSourceNote> octaveSource{{0, 22050, 60, 90, 0, 0.95}};
    assert(MultiInstrumentArrangementEngine::render(octaveSource, {octaveTrack}, tracks, summary));
    assert(MultiTrackMidiProjector::project(tracks, 44100.0, midiTracks, midiSummary));
    assert(midiTracks[0].events[0].data1 == 72);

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
