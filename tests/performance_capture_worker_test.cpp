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
    assert(worker.setTempoBpm(96.0));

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
    assert(result.config.tempoBpm == 96.0);
    assert(result.config.quantize.tempoBpm == 96.0);
    assert(result.config.maqamIndex == 1);
    assert(result.config.tonic == 2);
    assert(result.rawTake.name == "HMS Take");
    assert(result.rawTake.events.size() == 2);
    assert(result.rawTake.events[0].samplePosition == 1100);
    assert(result.rawTake.events[1].samplePosition == 2500);
    assert(result.droppedEventCount == 0);

    // A stream of pitch frames is segmented into note events on the worker.
    assert(worker.start(config, 48000.0, "Pitch take"));
    for (int i = 0; i < 1000 && worker.state() == PerformanceCaptureWorkerState::Starting; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(worker.state() == PerformanceCaptureWorkerState::Recording);
    for (std::int64_t position = 0; position <= 6000; position += 512) {
        PerformanceEvent frame{};
        frame.kind = EventKind::Pitch;
        frame.samplePosition = position;
        frame.pitchCents = 6900.0;
        frame.rawPitchCents = 6892.0;
        frame.confidence = 0.95;
        frame.rms = 0.15;
        assert(worker.enqueue(frame));
    }
    PerformanceEvent silence{};
    silence.kind = EventKind::Pitch;
    silence.samplePosition = 11000;
    silence.confidence = 0.0;
    silence.rms = 0.0;
    assert(worker.enqueue(silence));
    PreRecordSessionResult pitchResult;
    assert(worker.stop(pitchResult));
    bool foundSegmentedNote = false;
    for (const auto& event : pitchResult.rawTake.events) {
        if (event.kind == EventKind::Note) {
            foundSegmentedNote = true;
            assert(event.durationSamples >= 1900.0);
            assert(event.pitchCents > 6890.0 && event.pitchCents < 6910.0);
            assert(event.rawPitchCents > 6880.0 && event.rawPitchCents < 6900.0);
        }
    }
    assert(foundSegmentedNote);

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
