#include "core/PreRecordSessionEngine.h"

#include <cassert>
#include <limits>

using namespace hms::core;

static InstrumentProfile makeInstrument() {
    InstrumentProfile profile;
    profile.id = "oud";
    profile.displayName = "Oud";
    profile.lowestMidiNote = 36;
    profile.highestMidiNote = 96;
    profile.midiChannel = 0;
    return profile;
}

int main() {
    PreRecordSessionConfig config;
    config.instruments = {makeInstrument()};
    config.tempoBpm = 120.0;
    config.quantize.tempoBpm = 120.0;
    config.maqamIndex = 1;
    config.tonic = 2;
    config.captureSource = CaptureSource::DawAudioTrack;

    PreRecordSessionEngine session;
    assert(session.state() == PreRecordSessionState::Empty);
    assert(!session.prepare(config, 7000.0));
    assert(!session.prepare(config, std::numeric_limits<double>::quiet_NaN()));
    assert(session.prepare(config, 48000.0, "Verse take"));
    assert(session.state() == PreRecordSessionState::Ready);
    assert(!session.append(PerformanceEvent{}));
    assert(!session.start(-1));
    assert(session.start(100));

    PerformanceEvent beforeStart{};
    beforeStart.kind = EventKind::Note;
    beforeStart.samplePosition = 99;
    beforeStart.durationSamples = 5000.0;
    beforeStart.pitchCents = 6000.0;
    beforeStart.confidence = 0.95;
    assert(!session.append(beforeStart));

    PerformanceEvent note{};
    note.kind = EventKind::Note;
    note.samplePosition = 1100;
    note.durationSamples = 5000.0;
    note.pitchCents = 6000.0;
    note.confidence = 0.95;
    assert(session.append(note));

    PerformanceEvent pitch{};
    pitch.kind = EventKind::Pitch;
    pitch.samplePosition = 2500;
    pitch.pitchCents = 6025.0;
    pitch.rawPitchCents = 6018.0;
    pitch.confidence = 0.9;
    assert(session.append(pitch));

    PerformanceEvent phrase{};
    phrase.kind = EventKind::PhraseBoundary;
    phrase.samplePosition = 8000;
    phrase.confidence = 1.0;
    assert(session.append(phrase));

    PreRecordSessionResult result;
    assert(session.finish(result));
    assert(session.state() == PreRecordSessionState::Completed);
    assert(result.config.tempoBpm == 120.0);
    assert(result.config.maqamIndex == 1);
    assert(result.config.tonic == 2);
    assert(result.rawTake.name == "Verse take");
    assert(result.rawTake.source == "DAW audio track");
    assert(result.rawTake.sampleRate == 48000.0);
    assert(result.rawTake.events.size() == 3);
    assert(result.rawTake.events[0].samplePosition == 1100);
    assert(result.refinedTake.events[0].samplePosition <
           result.rawTake.events[0].samplePosition);
    assert(result.refinedTake.events[1].samplePosition <
           result.rawTake.events[1].samplePosition);
    assert(result.quantizeSummary.quantizedOnsets == 1);
    assert(session.capturedTake().events[0].samplePosition == 1100);
    assert(!session.start());
    assert(!session.finish(result));

    session.reset();
    assert(session.state() == PreRecordSessionState::Empty);
    assert(session.prepare(config, 44100.0));
    assert(session.start(0));
    assert(session.cancel());
    assert(session.state() == PreRecordSessionState::Ready);
    assert(session.capturedTake().events.empty());
    return 0;
}
