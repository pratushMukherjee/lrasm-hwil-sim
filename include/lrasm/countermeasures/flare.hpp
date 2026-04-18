#pragma once

#include "lrasm/countermeasures/i_countermeasure.hpp"
#include "lrasm/truth/scenario.hpp"

namespace lrasm {

// IR flare: I(t) = I_peak * exp(-(t-t_deploy)/tau_burn).
class Flare : public ICountermeasure {
  public:
    explicit Flare(const FlareEvent& evt);

    bool is_active(double t_s) const override;

    double intensity_w_sr(double t_s) const;

    Vec3 position(double t_s) const;

    const FlareEvent& event() const { return evt_; }

  private:
    FlareEvent evt_;
};

} // namespace lrasm
