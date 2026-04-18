#pragma once

#include "lrasm/countermeasures/i_countermeasure.hpp"
#include "lrasm/truth/scenario.hpp"

namespace lrasm {

// Chaff cloud signature: sigma(t) = sigma0 * (1 - exp(-tau/tau_rise)) * exp(-tau/tau_bloom).
class ChaffCloud : public ICountermeasure {
  public:
    explicit ChaffCloud(const ChaffEvent& evt);

    bool is_active(double t_s) const override;

    // RCS contribution at time t_s.
    double rcs_m2(double t_s) const;

    Vec3 position(double t_s) const;

    const ChaffEvent& event() const { return evt_; }

  private:
    ChaffEvent evt_;
};

} // namespace lrasm
