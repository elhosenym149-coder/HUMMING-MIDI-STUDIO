#include "core/PerformanceCaptureWorker.h"

#include <cassert>
#include <chrono>
#include <thread>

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

static PreRecordSessionConfig makeConfig() {
    PreRecordSessionConfig config;
    config.instruments = {makeInstrument()};
    config.tempoBpm = 120.0;
    config.quantize.tempoBpm = 120.0;
    config.maqamIndex = 1;
    config.tonic = 2;
    config.captureSource = CaptureSource::DawAudioTrack;
    return config;
}

int main() {
    auto config = makeConfig();
    PerformanceCaptureWorker worker;
    PreRecordSessionResult empty;

    assert(!worker.stop(empty));
    assert(!worker.start(config, 7000.0));
    assert(worker.start(config, 48000.0));

    for (int i = 0; i < 1000 &&
         worker.state() == PerformanceCaptureWorkerState::Starting; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(worker.state() == PerformanceCaptureWorkerState::Recording);

    PerformanceEvent note{};
    note.kind = EventKind::Note;
    note.samplePosition = 1100;
    note.durationSamples = 5000.0;
    note.pitchCents = 6000.0;
    note.rawPitchCents = 5988.0;
    note.confidence = 0.95;
    note.velocity = 90;
    assert(worker.enqueue(note));

    PerformanceEvent pitch{};
    pitch.kind = EventKind::Pitch;
    pitch.samplePosition = 2500;
    pitch.pitchCents = 6025.0;
    pitch.rawPitchCents = 6018.0;
    pitch.confidence = 0.9;
    assert(worker.enqueue(pitch));

    PreRecordSessionResult result;
    assert(worker.stop(result));
    assert(worker.state() == PerformanceCaptureWorkerState::Finished);
    assert(!worker.failed());
    assert(result.config.tempoBpm == 120.0);
    assert(result.config.maqamIndex == 1);
    assert(result.config.tonic == 2);
    assert(result.rawTake.name == "HMS Take");
    assert(result.rawTake.events.size() == 2);
    assert(result.rawTake.events[0].samplePosition == 1100);
    assert(result.rawTake.events[1].samplePosition == 2500);
    assert(result.droppedEventCount == 0);

    assert(worker.start(config, 44100.0, "Second take"));
    for (int i = 0; i < 1000 &&
         worker.state() == PerformanceCaptureWorkerState::Starting; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(worker.state() == PerformanceCaptureWorkerState::Recording);
    PreRecordSessionResult second;
    assert(worker.stop(second));
    assert(second.rawTake.name == "Second take");
    assert(second.rawTake.events.empty());
    return 0;
}
