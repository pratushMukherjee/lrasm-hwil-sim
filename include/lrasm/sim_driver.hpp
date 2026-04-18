#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "lrasm/clock.hpp"
#include "lrasm/sensors/gps.hpp"
#include "lrasm/sensors/i_sensor.hpp"
#include "lrasm/sensors/imu.hpp"
#include "lrasm/sensors/ir_seeker.hpp"
#include "lrasm/sensors/rf_seeker.hpp"
#include "lrasm/truth/scenario.hpp"
#include "lrasm/util/logger.hpp"

namespace lrasm {

struct SimResult {
    std::uint64_t steps{0};
    double closest_approach_m{1.0e18};
    double duration_s{0.0};
};

// Runs a scenario deterministically. `logger` may be null.
// Optional `per_step` callback receives the telemetry record as it is produced
// (used by the HWIL bridge to forward live telemetry).
SimResult run_scenario(const Scenario& sc, IClock& clock, BinaryLogger* logger,
                       std::function<void(const TelemetryRecord&)> per_step = {});

} // namespace lrasm
