#include "core/UniversalMidiCompositionPipeline.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace hms::core;

static InstrumentProfile profile(const char* id, const char* name, int channel,
                                 int low = 0, int high = 127) {
    InstrumentProfile p;
    p.id = id;
    p.displayName = name;
    p.midiChannel = static_cast<std::uint8_t>(channel);
    p.lowestMidiNote = low;
    p.highestMidiNote = high;
    p.pitchBendRangeSemitones = 2;
    return p;
}

int main() {
    const std::vector<ArrangementSourceNote> melody{
        {0, 10000, 60, 100, 0, 0.98},
        {12000, 10000, 62, 96, 0, 0.98},
        {24000, 10000, 64, 98, 0, 0.98},
        {36000, 10000, 67, 100, 0, 0.98},
    };

    UniversalMidiCompositionRequest request;
    request.sampleRate = 48000.0;
    request.tempoBpm = 120.0;
    request.ticksPerQuarter = 480;
    request.includePercussion = true;
    request.leadInstrument = profile("lead", "Lead", 0, 48, 96);
    request.chordInstrument = profile("piano", "Piano Chords", 1, 36, 96);
    request.counterInstrument = profile("violin", "Violin Counterline", 2, 48, 96);
    request.bassInstrument = profile("bass", "Bass", 3, 0, 60);
    request.percussionInstrument = profile("drums", "Percussion", 9, 0, 127);
    request.harmonyOptions.tonicMidi = 60;
    request.harmonyOptions.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    request.harmonyOptions.chordWindowSamples = 24000;
    request.harmonyOptions.lowestRootMidi = 36;
    request.harmonyOptions.highestRootMidi = 60;
    request.counterOptions.tonicMidi = 60;
    request.counterOptions.scaleDegreesCents = {0, 200, 400, 500, 700, 900, 1100};
    request.counterOptions.lowestMidiNote = 48;
    request.counterOptions.highestMidiNote = 84;
    request.counterOptions.maximumCounterLeapCents = 1200;
    request.counterOptions.densityPermille = 1000;

    std::vector<std::uint8_t> bytes;
    UniversalMidiCompositionSummary summary;
    assert(UniversalMidiCompositionPipeline::compose(
        melody, request, bytes, summary));
    assert(bytes.size() > 32);
    assert(bytes[0] == 'M' && bytes[1] == 'T' &&
           bytes[2] == 'h' && bytes[3] == 'd');
    assert(bytes[8] == 0 && bytes[9] == 1); // Type-1 SMF.
    assert(bytes[10] == 0 && bytes[11] == 6); // 5 instrument tracks + tempo track.
    assert(summary.midi.tracks == 6);
    assert(summary.projection.tracks == 5);
    assert(summary.harmonySegments > 0);
    assert(summary.counterMelodyNotes > 0);
    assert(summary.midi.notes > 0);

    // Disabling accompaniment roles yields a lead-only MIDI file plus tempo track.
    request.includeChords = false;
    request.includeCounterMelody = false;
    request.includeBass = false;
    request.includePercussion = false;
    assert(UniversalMidiCompositionPipeline::compose(
        melody, request, bytes, summary));
    assert(summary.projection.tracks == 1);
    assert(summary.midi.tracks == 2);

    // Invalid selected profile fails safely and does not publish partial MIDI.
    request.includeChords = true;
    request.chordInstrument.displayName.clear();
    assert(!UniversalMidiCompositionPipeline::compose(
        melody, request, bytes, summary));
    assert(bytes.empty());

    request.chordInstrument.displayName = "Piano Chords";
    request.chordInstrument.midiChannel = request.leadInstrument.midiChannel;
    assert(!UniversalMidiCompositionPipeline::compose(
        melody, request, bytes, summary));
    assert(bytes.empty());
    return 0;
}
