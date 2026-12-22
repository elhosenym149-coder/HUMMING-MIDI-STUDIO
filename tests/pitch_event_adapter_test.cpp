#include "core/PitchEventAdapter.h"

#include <cassert>
#include <cmath>

int main() {
    hms::core::PerformanceTake take;
    take.sampleRate = 48000.0;
    hms::dsp::PitchEstimate estimate{};
    estimate.voiced = true;
    estimate.frequencyHz = 440.0;
    estimate.confidence = 0.92;

    assert(hms::core::PitchEventAdapter::appendEstimate(take, estimate, 1024, 0.8));
    assert(take.events.size() == 1);
    const auto& event = take.events.front();
    assert(event.kind == hms::core::EventKind::Pitch);
    assert(event.origin == hms::core::EventOrigin::Detected);
    assert(event.samplePosition == 1024);
    assert(std::abs(event.pitchCents - 6900.0) < 0.001);
    assert(std::abs(event.value - 440.0) < 0.001);
    assert(std::abs(event.confidence - 0.92) < 0.001);

    estimate.confidence = 0.2;
    assert(!hms::core::PitchEventAdapter::appendEstimate(take, estimate, 2048, 0.8));
    estimate.voiced = false;
    assert(!hms::core::PitchEventAdapter::appendEstimate(take, estimate, 2048));
    assert(take.events.size() == 1);
    return 0;
}
