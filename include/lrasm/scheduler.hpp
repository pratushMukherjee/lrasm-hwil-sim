#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "lrasm/clock.hpp"

namespace lrasm {

// Step function invoked each tick. dt is the fixed step (seconds).
// Returning false stops the scheduler.
using StepFn = std::function<bool(double dt, NanosecondsRep t_ns)>;

struct ScheduledTask {
    std::string name;
    StepFn step;
};

enum class RunMode {
    kRealTime,
    kFastSim,
};

// Deterministic fixed-step scheduler. Tasks run in declared order every tick.
class Scheduler {
  public:
    explicit Scheduler(IClock& clock, double hz = 100.0, RunMode mode = RunMode::kFastSim);

    void add(const std::string& name, StepFn fn);

    // Run until sim time reaches t_end_ns or any task returns false.
    // Returns the number of full steps executed.
    std::uint64_t run_until(NanosecondsRep t_end_ns);

    double dt() const { return dt_; }
    NanosecondsRep step_ns() const { return step_ns_; }
    std::uint64_t step_count() const { return step_count_; }

    void set_mode(RunMode m) { mode_ = m; }

  private:
    IClock& clock_;
    double dt_;
    NanosecondsRep step_ns_;
    RunMode mode_;
    std::vector<ScheduledTask> tasks_;
    std::uint64_t step_count_{0};
    NanosecondsRep next_tick_ns_{0};
    bool started_{false};
};

} // namespace lrasm
