#include "lrasm/countermeasures/flare.hpp"

#include <cmath>

namespace lrasm {

Flare::Flare(const FlareEvent& evt) : evt_(evt) {}

bool Flare::is_active(double t_s) const {
    if (t_s < evt_.t_s) return false;
    return intensity_w_sr(t_s) > 1.0;
}

double Flare::intensity_w_sr(double t_s) const {
    if (t_s < evt_.t_s) return 0.0;
    return evt_.i_peak_w_sr * std::exp(-(t_s - evt_.t_s) / evt_.tau_burn_s);
}

Vec3 Flare::position(double t_s) const {
    if (t_s < evt_.t_s) return evt_.position;
    const double tau = t_s - evt_.t_s;
    return evt_.position + evt_.velocity * tau;
}

} // namespace lrasm
