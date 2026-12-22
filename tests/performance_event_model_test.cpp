#include "core/PerformanceEventModel.h"

#include <cassert>
#include <cmath>

int main() {
    hms::core::PerformanceTake take;
    take.name = "humming take";
    take.source = "microphone";
    take.sampleRate = 48000.0;

    hms::core::PerformanceEvent later{};
    later.kind = hms::core::EventKind::Pitch;
    later.samplePosition = 960;
    later.pitchCents = 6123.5;
    later.confidence = 0.94;
    later.channel = 0;
    later.velocity = 80;

    hms::core::PerformanceEvent earlier = later;
    earlier.samplePosition = 480;
    earlier.pitchCents = 6000.0;

    assert(take.append(later));
    assert(take.append(earlier));
    assert(take.isValid());
    assert(take.normalize());
    assert(take.events[0].samplePosition == 480);
    assert(take.events[1].samplePosition == 960);
    assert(std::abs(take.events[1].pitchCents - 6123.5) < 0.001);

    auto invalid = later;
    invalid.confidence = 1.2;
    assert(!take.append(invalid));

    invalid = later;
    invalid.samplePosition = -1;
    assert(!invalid.isValid());

    take.clear();
    assert(take.events.empty());
    return 0;
}
