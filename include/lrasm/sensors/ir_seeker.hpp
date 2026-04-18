#pragma once

#include <cstdint>

#include "lrasm/sensors/i_sensor.hpp"
#include "lrasm/util/rng.hpp"

namespace lrasm {

struct IrMeasurement {
    bool tracking{false};
    double bearing_rad{0.0};
    double intensity_w_sr{0.0};
    bool locked_on_flare{false};
};

// IR seeker: locks on brightest in-FOV source unless target/flare ratio keeps
// target above discriminator threshold.
//
// Flare intensity: I(t) = I_peak * exp(-(t-t_deploy)/tau_burn).
class IrSeeker {
  public:
    IrSeeker(const SensorConfig& cfg, std::uint64_t subsystem_seed);

    IrMeasurement step(const TruthScene& scene);

  private:
    SensorConfig cfg_;
    Rng rng_;
};

} // namespace lrasm
