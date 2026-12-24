#include "core/PitchContourRecorder.h"

#include <cassert>
#include <cmath>

static hms::dsp::PitchEstimate pitch(double cents) {
    hms::dsp::PitchEstimate e{};
    e.voiced = true;
    e.frequencyHz = 440.0 * std::pow(2.0, (cents - 6900.0) / 1200.0);
    e.confidence = 0.95;
    e.rms = 0.1;
    return e;
}

int main() {
    hms::core::PerformanceTake take;
    hms::core::PitchContourRecorder::Config cfg;
    cfg.minimumConfidence = 0.5;
    hms::core::PitchContourRecorder recorder(cfg);

    // Synthetic vibrato and glide contour: every frame remains editable data.
    const double contour[] = {6900.0, 6912.0, 6920.0, 6911.0, 6898.0,
                              6888.0, 6896.0, 6925.0, 6960.0, 7000.0};
    for (int i = 0; i < 10; ++i)
        assert(recorder.push(pitch(contour[i]), i * 256, take));
    assert(take.events.size() == 10);
    assert(take.events.front().kind == hms::core::EventKind::Pitch);
    assert(std::abs(take.events[2].rawPitchCents - 6920.0) < 0.001);
    assert(std::abs(take.events.back().rawPitchCents - 7000.0) < 0.001);
    assert(!recorder.push(pitch(7010.0), 2304, take)); // duplicate/out-of-order time
    assert(!recorder.push({}, 2816, take)); // unvoiced frame is not a pitch point
    assert(take.events.size() == 10);
    return 0;
}
