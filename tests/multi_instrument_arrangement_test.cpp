#include "core/MultiTrackMidiProjector.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <limits>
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

    // Rendering is transactional: an invalid later lane must not expose
    // the valid earlier lane as if it were a complete arrangement.
    TrackPlan invalidLaterLane = bass;
    invalidLaterLane.instrument = InstrumentProfile{};
    assert(!MultiInstrumentArrangementEngine::render(
        source, {lead, invalidLaterLane}, tracks, summary));
    assert(tracks.empty());
    assert(summary.sourceNotes == 0 && summary.generatedNotes == 0 &&
           summary.rejectedOutOfRange == 0);

    // Extreme arpeggio steps must not overflow signed sample positions when
    // the source/segment begins close to INT64_MAX.
    const auto nearEnd = std::numeric_limits<std::int64_t>::max() - 100;
    ArrangementHarmonySegment edgeHarmony{nearEnd, 100, 60, {0, 4, 7}};
    TrackPlan edgeArp; edgeArp.role = TrackRole::Arpeggio;
    edgeArp.instrument = profile("edge-arp", 48, 96, 5);
    edgeArp.harmony = {edgeHarmony};
    edgeArp.arpeggioStepSamples = std::numeric_limits<std::int64_t>::max();
    assert(MultiInstrumentArrangementEngine::render({}, {edgeArp}, tracks, summary));
    assert(tracks.size() == 1 && tracks[0].events.size() == 1);
    assert(tracks[0].events[0].samplePosition == nearEnd);

    TrackPlan legacyEdgeArp = edgeArp;
    legacyEdgeArp.harmony.clear();
    std::vector<ArrangementSourceNote> edgeSource{{nearEnd, 100, 60, 90, 0, 1.0}};
    assert(MultiInstrumentArrangementEngine::render(edgeSource,
        {legacyEdgeArp}, tracks, summary));
    assert(tracks.size() == 1 && tracks[0].events.size() == 1);
    assert(tracks[0].events[0].samplePosition == nearEnd);

    // Legacy arpeggio notes must never spill beyond the source note's duration.
    std::vector<ArrangementSourceNote> shortArpSource{{0, 1000, 60, 90, 0, 1.0}};
    TrackPlan shortArp = arp;
    shortArp.arpeggioStepSamples = 5000;
    assert(MultiInstrumentArrangementEngine::render(shortArpSource,
        {shortArp}, tracks, summary));
    assert(tracks.size() == 1 && tracks[0].events.size() == 1);
    assert(tracks[0].events[0].samplePosition == 0);
    assert(tracks[0].events[0].durationSamples == 1000.0);

    // Explicit harmony produces independent accompaniment, not a copy of the lead.
    std::vector<ArrangementSourceNote> melody{{0, 22050, 72, 100, 0, 0.98},
                                               {22050, 22050, 74, 96, 0, 0.97}};
    ArrangementHarmonySegment cMajor{0, 44100, 48, {0, 4, 7}};
    ArrangementHarmonySegment fMajor{44100, 44100, 53, {0, 4, 7}};
    TrackPlan harmonicBass; harmonicBass.role = TrackRole::Bass;
    harmonicBass.instrument = profile("harmonic-bass", 28, 55, 1);
    harmonicBass.harmony = {cMajor, fMajor};
    harmonicBass.bassOctaveOffset = -12;
    TrackPlan piano; piano.role = TrackRole::Chordal;
    piano.instrument = profile("piano", 48, 88, 2);
    piano.harmony = {cMajor, fMajor};
    TrackPlan drums; drums.role = TrackRole::Percussion;
    drums.instrument = profile("gm-drums", 35, 81, 9);
    drums.rhythmPattern = {{0, 3000, 36, 100}, {11025, 3000, 38, 85},
                           {22050, 3000, 42, 70}, {33075, 3000, 38, 85}};
    assert(MultiInstrumentArrangementEngine::render(melody,
        {harmonicBass, piano, drums}, tracks, summary));
    assert(tracks.size() == 3);
    assert(tracks[0].events.size() == 2);
    assert(tracks[0].events[0].pitchCents == 3600.0); // C2 from C3 root
    assert(tracks[0].events[1].pitchCents == 4100.0); // F2 from F3 root
    assert(tracks[1].events.size() == 6);
    assert(tracks[1].events[0].pitchCents == 4800.0);
    assert(tracks[1].events[1].pitchCents == 5200.0);
    assert(tracks[1].events[2].pitchCents == 5500.0);
    assert(tracks[2].events.size() == 4);
    assert(tracks[2].events[0].pitchCents == 3600.0);
    assert(tracks[2].events[1].pitchCents == 3800.0);
    assert(tracks[2].events[0].samplePosition == 0);
    assert(tracks[2].events[1].samplePosition == 11025);
    assert(summary.generatedNotes == 12);
    // A supplied drum pattern is independent of both lead pitches and lead timing.
    assert(tracks[2].events[2].samplePosition == 22050);
    assert(tracks[2].events[2].pitchCents == 4200.0);

    // Explicit harmony can carry quarter-tone offsets into the MIDI projector.
    ArrangementHarmonySegment maqamHarmony{0, 22050, 60, {0, 2, 4}};
    maqamHarmony.chordIntervalCents = {0, 50, -50};
    TrackPlan maqamKeys; maqamKeys.role = TrackRole::Chordal;
    maqamKeys.instrument = profile("maqam-keys", 48, 84, 6);
    maqamKeys.harmony = {maqamHarmony};
    assert(MultiInstrumentArrangementEngine::render({}, {maqamKeys}, tracks, summary));
    assert(tracks.size() == 1 && tracks[0].events.size() == 3);
    assert(tracks[0].events[0].pitchCents == 6000.0);
    assert(tracks[0].events[1].pitchCents == 6250.0);
    assert(tracks[0].events[2].pitchCents == 6350.0);

    // Same-channel simultaneous notes requiring different bends are rejected
    // by the MIDI projector (standard MIDI pitch bend is channel-wide).
    assert(!MultiTrackMidiProjector::project(tracks, 44100.0, midiTracks, midiSummary));
    ArrangementHarmonySegment invalidMaqamHarmony = maqamHarmony;
    invalidMaqamHarmony.chordIntervalCents = {0, 50};
    TrackPlan invalidMaqamPlan = maqamKeys;
    invalidMaqamPlan.harmony = {invalidMaqamHarmony};
    assert(!MultiInstrumentArrangementEngine::render({}, {invalidMaqamPlan}, tracks, summary));
    assert(tracks.empty());

    // Groove presets create explicit tempo-derived patterns independent of melody.
    PercussionNoteMap arabicMap;
    arabicMap.dum = 60; arabicMap.tek = 62;
    std::vector<RhythmPatternStep> maqsum;
    assert(MultiInstrumentArrangementEngine::buildRhythmPattern(
        GroovePreset::Maqsum4_4, 44100.0, 120.0, 2, arabicMap, maqsum));
    assert(maqsum.size() == 12);
    assert(maqsum[0].offsetSamples == 0 && maqsum[0].midiNote == 60);
    assert(maqsum[1].offsetSamples == 22050 && maqsum[1].midiNote == 62);
    assert(maqsum[6].offsetSamples == 88200); // second bar starts at 2 seconds
    std::vector<RhythmPatternStep> malfuf;
    assert(MultiInstrumentArrangementEngine::buildRhythmPattern(
        GroovePreset::Malfuf2_4, 44100.0, 120.0, 1, arabicMap, malfuf));
    assert(malfuf.size() == 4 && malfuf.back().offsetSamples == 33075);
    std::vector<RhythmPatternStep> saidi;
    assert(MultiInstrumentArrangementEngine::buildRhythmPattern(
        GroovePreset::Saidi4_4, 44100.0, 120.0, 1, arabicMap, saidi));
    assert(saidi.size() == 6 && saidi[0].midiNote == 60 &&
        saidi[2].midiNote == 60);
    std::vector<RhythmPatternStep> wahda;
    assert(MultiInstrumentArrangementEngine::buildRhythmPattern(
        GroovePreset::Wahda4_4, 44100.0, 120.0, 1, arabicMap, wahda));
    assert(wahda.size() == 2 && wahda[1].offsetSamples == 44100);
    std::vector<RhythmPatternStep> pop;
    assert(MultiInstrumentArrangementEngine::buildRhythmPattern(
        GroovePreset::StraightPop4_4, 44100.0, 120.0, 1, {}, pop));
    assert(pop.size() == 12);
    assert(pop[0].midiNote == 42 && pop[1].midiNote == 36);
    std::vector<RhythmPatternStep> invalidGroove{{1,1,1,1}};
    assert(!MultiInstrumentArrangementEngine::buildRhythmPattern(
        GroovePreset::Maqsum4_4, 44100.0, 0.0, 1, {}, invalidGroove));
    assert(invalidGroove.empty());
    PercussionNoteMap invalidMap; invalidMap.tek = 128;
    assert(!MultiInstrumentArrangementEngine::buildRhythmPattern(
        GroovePreset::Maqsum4_4, 44100.0, 120.0, 1, invalidMap, invalidGroove));
    assert(invalidGroove.empty());

    TrackPlan generatedDarbuka; generatedDarbuka.role = TrackRole::Percussion;
    generatedDarbuka.instrument = profile("arabic-percussion", 35, 81, 9);
    generatedDarbuka.rhythmPattern = maqsum;
    assert(MultiInstrumentArrangementEngine::render(melody, {generatedDarbuka}, tracks, summary));
    assert(tracks.size() == 1 && tracks[0].events.size() == 12);
    assert(tracks[0].events[0].pitchCents == 6000.0);
    assert(tracks[0].events[0].samplePosition == 0);
    assert(tracks[0].events[1].samplePosition == 22050);

    source[0].durationSamples = 0;
    assert(!MultiInstrumentArrangementEngine::render(source, {lead}, tracks, summary));
    return 0;
}
