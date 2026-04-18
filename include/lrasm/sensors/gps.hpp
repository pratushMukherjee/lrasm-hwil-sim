#pragma once

#include <cstdint>

#include "lrasm/sensors/i_sensor.hpp"
#include "lrasm/util/rng.hpp"

namespace lrasm {

struct GpsMeasurement {
    bool valid{false};
    Vec3 position{0.0, 0.0, 0.0};
};

// GPS receiver. In jamming window, returns NO_FIX (valid=false).
class Gps {
  public:
    Gps(const SensorConfig& cfg, std::uint64_t subsystem_seed);

    GpsMeasurement step(const TruthScene& scene);

  private:
    SensorConfig cfg_;
    Rng rng_;
};

} // namespace lrasm
