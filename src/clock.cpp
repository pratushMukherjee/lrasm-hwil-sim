#include "lrasm/clock.hpp"

#include <thread>

namespace lrasm {

SteadyClock::SteadyClock() : epoch_(std::chrono::steady_clock::now()) {}

NanosecondsRep SteadyClock::now_ns() const {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now() - epoch_)
        .count();
}

void SteadyClock::sleep_until_ns(NanosecondsRep target_ns) {
    const auto now_ns_val = now_ns();
    if (target_ns <= now_ns_val) return;
    std::this_thread::sleep_for(std::chrono::nanoseconds(target_ns - now_ns_val));
}

FakeClock::FakeClock(NanosecondsRep start_ns) : now_(start_ns) {}

NanosecondsRep FakeClock::now_ns() const {
    return now_;
}

void FakeClock::sleep_until_ns(NanosecondsRep target_ns) {
    if (target_ns > now_) now_ = target_ns;
}

void FakeClock::advance_ns(NanosecondsRep delta_ns) {
    now_ += delta_ns;
}

void FakeClock::advance_ms(double ms) {
    now_ += static_cast<NanosecondsRep>(ms * 1.0e6);
}

} // namespace lrasm
