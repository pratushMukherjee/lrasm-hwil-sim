#pragma once

#include <chrono>
#include <cstdint>
#include <memory>

namespace lrasm {

using NanosecondsRep = std::int64_t;

// Abstracts time. Real runs use SteadyClock; tests use FakeClock for deterministic
// stepping without any wall-clock dependence.
class IClock {
  public:
    virtual ~IClock() = default;

    // Monotonic time in nanoseconds.
    virtual NanosecondsRep now_ns() const = 0;

    // Sleep (or advance fake) until monotonic now_ns() >= target_ns.
    virtual void sleep_until_ns(NanosecondsRep target_ns) = 0;
};

class SteadyClock : public IClock {
  public:
    SteadyClock();
    NanosecondsRep now_ns() const override;
    void sleep_until_ns(NanosecondsRep target_ns) override;

  private:
    std::chrono::steady_clock::time_point epoch_;
};

class FakeClock : public IClock {
  public:
    explicit FakeClock(NanosecondsRep start_ns = 0);
    NanosecondsRep now_ns() const override;
    void sleep_until_ns(NanosecondsRep target_ns) override;

    // Manually advance the clock.
    void advance_ns(NanosecondsRep delta_ns);
    void advance_ms(double ms);

  private:
    NanosecondsRep now_{0};
};

} // namespace lrasm
