#include "lrasm/countermeasures/chaff_cloud.hpp"

#include <cmath>

namespace lrasm {

ChaffCloud::ChaffCloud(const ChaffEvent& evt) : evt_(evt) {}

bool ChaffCloud::is_active(double t_s) const {
    if (t_s < evt_.t_s) return false;
    // Active until contribution falls below ~1 m^2.
    return rcs_m2(t_s) > 1.0;
}

double ChaffCloud::rcs_m2(double t_s) const {
    if (t_s < evt_.t_s) return 0.0;
    const double tau = t_s - evt_.t_s;
    const double rise = 1.0 - std::exp(-tau / evt_.tau_rise_s);
    const double bloom = std::exp(-tau / evt_.tau_bloom_s);
    return evt_.sigma0_m2 * rise * bloom;
}

Vec3 ChaffCloud::position(double t_s) const {
    if (t_s < evt_.t_s) return evt_.position;
    const double tau = t_s - evt_.t_s;
    return evt_.position + evt_.velocity * tau;
}

} // namespace lrasm
