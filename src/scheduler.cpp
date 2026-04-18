#include "lrasm/scheduler.hpp"

namespace lrasm {

Scheduler::Scheduler(IClock& clock, double hz, RunMode mode)
    : clock_(clock), dt_(1.0 / hz),
      step_ns_(static_cast<NanosecondsRep>(1.0e9 / hz)), mode_(mode) {}

void Scheduler::add(const std::string& name, StepFn fn) {
    tasks_.push_back({name, std::move(fn)});
}

std::uint64_t Scheduler::run_until(NanosecondsRep t_end_ns) {
    if (!started_) {
        next_tick_ns_ = clock_.now_ns();
        started_ = true;
    }

    std::uint64_t executed = 0;
    while (clock_.now_ns() + 1 <= t_end_ns) {
        for (auto& task : tasks_) {
            if (!task.step(dt_, clock_.now_ns())) return executed;
        }
        ++step_count_;
        ++executed;
        next_tick_ns_ += step_ns_;

        if (mode_ == RunMode::kRealTime) {
            clock_.sleep_until_ns(next_tick_ns_);
        } else {
            // FakeClock or fast-sim: jump to next tick time.
            clock_.sleep_until_ns(next_tick_ns_);
        }
        if (next_tick_ns_ > t_end_ns) break;
    }
    return executed;
}

} // namespace lrasm
