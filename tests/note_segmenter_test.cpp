#include "core/NoteSegmenter.h"

#include <cassert>
#include <cmath>

static hms::dsp::PitchEstimate voiced(double hz, double confidence = 0.9,
                                      double rms = 0.08) {
    hms::dsp::PitchEstimate e{};
    e.voiced = true;
    e.frequencyHz = hz;
    e.confidence = confidence;
    e.rms = rms;
    return e;
}

int main() {
    hms::core::PerformanceTake take;
    take.sampleRate = 48000.0;
    hms::core::NoteSegmenter::Config cfg;
    cfg.minimumConfidence = 0.6;
    cfg.transitionCents = 80.0;
    cfg.releaseSamples = 1000;
    cfg.minimumNoteSamples = 500;
    hms::core::NoteSegmenter segmenter(cfg);

    assert(!segmenter.push(voiced(440.0), 0, take));
    assert(!segmenter.push(voiced(441.0), 512, take));
    assert(!segmenter.push(voiced(440.0), 1024, take));
    assert(!segmenter.push({}, 1536, take));
    assert(segmenter.push({}, 2560, take));
    assert(take.events.size() == 1);
    assert(take.events[0].kind == hms::core::EventKind::Note);
    assert(take.events[0].samplePosition == 0);
    assert(take.events[0].durationSamples == 2024.0);
    assert(std::abs(take.events[0].pitchCents - 6900.0) < 5.0);
    assert(take.events[0].velocity > 0 && take.events[0].velocity <= 127);

    // A clear pitch transition closes the first note and starts the next.
    assert(!segmenter.push(voiced(440.0), 3000, take));
    assert(segmenter.push(voiced(523.251), 3512, take));
    assert(take.events.size() == 2);
    assert(take.events[1].samplePosition == 3000);
    assert(!segmenter.push(voiced(523.251), 4024, take));
    assert(segmenter.flush(take));
    assert(take.events.size() == 3);
    assert(take.events[2].samplePosition == 3512);
    assert(take.events[2].durationSamples == 512.0);
    return 0;
}
