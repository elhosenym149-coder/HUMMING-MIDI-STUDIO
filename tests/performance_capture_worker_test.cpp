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
         worker.state() != PerformanceCaptureWorkerState::Recording; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(worker.state() == PerformanceCaptureWorkerState::Recording);
    PreRecordSessionResult second;
    assert(worker.stop(second));
    assert(second.rawTake.name == "Second take");
    assert(second.rawTake.events.empty());

    PerformanceCaptureWorker multiTakeWorker;
    assert(multiTakeWorker.start(config, 48000.0, "Multi take", false));
    assert(multiTakeWorker.state() == PerformanceCaptureWorkerState::Idle);
    assert(multiTakeWorker.setTempoBpm(110.0));
    assert(multiTakeWorker.requestCapture(true));
    for (int i = 0; i < 1000 &&
         multiTakeWorker.state() != PerformanceCaptureWorkerState::Recording; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(multiTakeWorker.state() == PerformanceCaptureWorkerState::Recording);
    PerformanceEvent firstTakeNote{};
    firstTakeNote.kind = EventKind::Note;
    firstTakeNote.samplePosition = 100;
    firstTakeNote.durationSamples = 2400.0;
    firstTakeNote.pitchCents = 6000.0;
    firstTakeNote.rawPitchCents = 5995.0;
    firstTakeNote.confidence = 0.95;
    firstTakeNote.velocity = 88;
    assert(multiTakeWorker.enqueue(firstTakeNote));
    assert(multiTakeWorker.requestCapture(false));
    for (int i = 0; i < 1000 &&
         multiTakeWorker.state() != PerformanceCaptureWorkerState::Idle; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(multiTakeWorker.state() == PerformanceCaptureWorkerState::Idle);

    const auto firstSnapshot = multiTakeWorker.snapshotCompletedTakes();
    assert(firstSnapshot.size() == 1);
    assert(firstSnapshot.front().rawTake.name == "Multi take");
    assert(firstSnapshot.front().config.tempoBpm == 110.0);

    // Settings changed while the service is idle must affect only the next Take.
    multiTakeWorker.setNextTakeOptions(5, 7, 2, 2, 26, 4);
    assert(multiTakeWorker.setTempoBpm(98.0));
    assert(multiTakeWorker.requestCapture(true));
    for (int i = 0; i < 1000 &&
         multiTakeWorker.state() != PerformanceCaptureWorkerState::Recording; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(multiTakeWorker.state() == PerformanceCaptureWorkerState::Recording);
    PerformanceEvent secondTakeNote = firstTakeNote;
    secondTakeNote.samplePosition = 900;
    assert(multiTakeWorker.enqueue(secondTakeNote));
    assert(multiTakeWorker.requestCapture(false));
    for (int i = 0; i < 1000 &&
         multiTakeWorker.state() != PerformanceCaptureWorkerState::Idle; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

    const auto secondSnapshot = multiTakeWorker.snapshotCompletedTakes();
    assert(secondSnapshot.size() == 2);
    assert(secondSnapshot[0].rawTake.name == "Multi take");
    assert(secondSnapshot[1].rawTake.name == "Multi take 2");
    assert(secondSnapshot[1].config.tempoBpm == 98.0);
    assert(secondSnapshot[1].config.maqamIndex == 5);
    assert(secondSnapshot[1].config.tonic == 7);
    assert(secondSnapshot[1].config.correctionMode == PitchCorrectionMode::Strict);
    assert(secondSnapshot[1].config.performanceSource == PerformanceSource::InstrumentSolo);
    assert(secondSnapshot[1].config.instruments.size() == 1);
    assert(secondSnapshot[1].config.instruments.front().id == "oud");
    assert(secondSnapshot[1].config.instruments.front().midiChannel == 4);
    assert(secondSnapshot[0].config.maqamIndex == 1);
    assert(secondSnapshot[0].config.tonic == 2);
    assert(secondSnapshot[0].config.instruments.front().midiChannel == 0);

    PreRecordSessionResult finalTake;
    assert(multiTakeWorker.stop(finalTake));
    assert(multiTakeWorker.completedTakes().size() == 2);
    assert(multiTakeWorker.completedTakes()[0].rawTake.name == "Multi take");
    assert(multiTakeWorker.completedTakes()[1].rawTake.name == "Multi take 2");
    assert(multiTakeWorker.completedTakes()[0].config.tempoBpm == 110.0);
    assert(multiTakeWorker.completedTakes()[1].config.tempoBpm == 98.0);
    assert(finalTake.rawTake.name == "Multi take 2");
    return 0;
}
