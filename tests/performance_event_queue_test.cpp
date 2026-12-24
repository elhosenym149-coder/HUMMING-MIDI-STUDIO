#include "core/PerformanceEventQueue.h"

#include <atomic>
#include <cassert>
#include <cstdint>
#include <thread>

using namespace hms::core;

static PerformanceEvent makeEvent(std::uint64_t position) {
    PerformanceEvent event{};
    event.kind = EventKind::Pitch;
    event.samplePosition = static_cast<std::int64_t>(position);
    event.pitchCents = 6900.0 + static_cast<double>(position % 1200);
    event.rawPitchCents = event.pitchCents - 12.5;
    event.confidence = 0.95;
    return event;
}

int main() {
    PerformanceEventQueue queue;
    PerformanceEvent event{};
    PerformanceEvent invalid{};
    invalid.samplePosition = -1;

    assert(!queue.tryPop(event));
    assert(!queue.tryPush(invalid));
    assert(queue.droppedEvents() == 0);

    for (std::uint32_t i = 0; i < PerformanceEventQueue::kCapacity; ++i)
        assert(queue.tryPush(makeEvent(i)));
    assert(!queue.tryPush(makeEvent(PerformanceEventQueue::kCapacity)));
    assert(queue.droppedEvents() == 1);

    for (std::uint32_t i = 0; i < PerformanceEventQueue::kCapacity; ++i) {
        assert(queue.tryPop(event));
        assert(event.samplePosition == static_cast<std::int64_t>(i));
    }
    assert(!queue.tryPop(event));

    queue.reset();
    assert(queue.droppedEvents() == 0);

    constexpr std::uint64_t count = 200000;
    std::atomic<bool> producerDone{false};
    std::atomic<bool> failed{false};
    std::thread producer([&] {
        for (std::uint64_t i = 0; i < count; ++i) {
            const auto item = makeEvent(i);
            while (!queue.tryPush(item)) std::this_thread::yield();
        }
        producerDone.store(true, std::memory_order_release);
    });

    std::uint64_t received = 0;
    while (!producerDone.load(std::memory_order_acquire) || received < count) {
        if (queue.tryPop(event)) {
            if (event.samplePosition != static_cast<std::int64_t>(received))
                failed.store(true, std::memory_order_relaxed);
            ++received;
        } else {
            std::this_thread::yield();
        }
    }
    producer.join();

    assert(!failed.load(std::memory_order_relaxed));
    assert(received == count);
    // A full-queue retry is counted as a rejected push attempt. The caller
    // must decide whether to retry (worker/test) or drop (real-time producer).
    return 0;
}
