#pragma once

#include "lrasm/countermeasures/i_countermeasure.hpp"
#include "lrasm/truth/scenario.hpp"

namespace lrasm {

// Noise or deception jammer. Noise: adds N_j = P_j * G_side / R^2 to seeker
// noise floor. Deception: can force false bearing if within main beam.
class Jammer : public ICountermeasure {
  public:
    explicit Jammer(const JammerEvent& evt);

    bool is_active(double t_s) const override;

    // Noise power contribution at missile position (W).
    double noise_power(const Vec3& missile_pos) const;

    const JammerEvent& event() const { return evt_; }

  private:
    JammerEvent evt_;
};

} // namespace lrasm
