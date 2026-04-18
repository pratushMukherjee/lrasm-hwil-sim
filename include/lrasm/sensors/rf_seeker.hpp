#pragma once

#include <cstdint>

#include "lrasm/sensors/i_sensor.hpp"
#include "lrasm/util/rng.hpp"

namespace lrasm {

struct RfMeasurement {
    bool tracking{false};
    double bearing_rad{0.0}; // horizontal bearing from missile (NED yaw)
    double range_m{0.0};
    double snr_db{-1.0e9};
    double rcs_m2{0.0};
};

// Monopulse RF seeker with chaff/jammer effects.
//
// Gain model:     G(alpha) = exp(-2.77 * (alpha/theta3db)^2)
// SNR:            SNR = Pt * G(alpha)^2 * RCS / (R^4 * N0)
// Noise:          bearing_meas = bearing_truth + N(0, sigma_angle / sqrt(SNR))
// Multi-scatterer: report RCS-weighted centroid bearing.
class RfSeeker {
  public:
    RfSeeker(const SensorConfig& cfg, std::uint64_t subsystem_seed);

    RfMeasurement step(const TruthScene& scene);

    // RCS lookup for a ship class and aspect angle (deg).
    static double lookup_rcs_m2(const std::string& class_name, double aspect_deg);

  private:
    SensorConfig cfg_;
    Rng rng_;
};

} // namespace lrasm
