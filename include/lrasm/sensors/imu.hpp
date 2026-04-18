#pragma once

#include <cstdint>

#include "lrasm/sensors/i_sensor.hpp"
#include "lrasm/util/rng.hpp"

namespace lrasm {

struct ImuMeasurement {
    Vec3 accel_ms2{0.0, 0.0, 0.0}; // specific force in body frame (no gravity here)
    Vec3 gyro_rads{0.0, 0.0, 0.0}; // body rotation rate
};

// Strap-down IMU. Bias evolves as random walk integrated with the truth clock.
class Imu {
  public:
    Imu(const SensorConfig& cfg, std::uint64_t subsystem_seed);

    ImuMeasurement step(const Vec3& truth_accel_body,
                        const Vec3& truth_gyro_body,
                        double dt_s);

    Vec3 accel_bias() const { return accel_bias_; }
    Vec3 gyro_bias() const { return gyro_bias_; }

  private:
    SensorConfig cfg_;
    Rng rng_;
    Vec3 accel_bias_;
    Vec3 gyro_bias_;
};

} // namespace lrasm
