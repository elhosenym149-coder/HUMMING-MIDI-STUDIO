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
    assert(std::abs(take.events[0].rawPitchCents - take.events[0].pitchCents) < 0.001);
    assert(take.events[0].velocity > 0 && take.events[0].velocity <= 127);

    assert(!segmenter.push(voiced(440.0), 3000, take));
    assert(segmenter.push(voiced(523.251), 3512, take));
    assert(take.events.size() == 2);
    assert(take.events[1].samplePosition == 3000);
    assert(!segmenter.push(voiced(523.251), 4024, take));
    assert(segmenter.flush(take));
    assert(take.events.size() == 3);
    assert(take.events[2].samplePosition == 3512);
    assert(take.events[2].durationSamples == 512.0);

    // Custom quarter-tone profile: raw measurement and corrected pitch coexist.
    hms::core::PerformanceTake maqamTake;
    hms::core::NoteSegmenter::Config maqamCfg;
    maqamCfg.minimumConfidence = 0.5;
    maqamCfg.minimumNoteSamples = 1;
    maqamCfg.useCustomTuning = true;
    maqamCfg.tuning.degreeCount = 7;
    maqamCfg.tuning.degreeCents = {{0.0, 200.0, 340.0, 500.0, 700.0, 900.0, 1050.0}};
    maqamCfg.tonicCents = 6900.0;
    maqamCfg.correctionStrength = 1.0;
    hms::core::NoteSegmenter maqamSegmenter(maqamCfg);
    const double rawCents = 6900.0 + 355.0;
    const double hz = 440.0 * std::pow(2.0, (rawCents - 6900.0) / 1200.0);
    assert(!maqamSegmenter.push(voiced(hz), 0, maqamTake));
    assert(maqamSegmenter.flush(maqamTake));
    assert(maqamTake.events.size() == 1);
    assert(std::abs(maqamTake.events[0].rawPitchCents - rawCents) < 0.001);
    assert(std::abs(maqamTake.events[0].pitchCents - 7240.0) < 0.001);
    return 0;
}
