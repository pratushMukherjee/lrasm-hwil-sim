#include "lrasm/countermeasures/jammer.hpp"

#include <cmath>

namespace lrasm {

Jammer::Jammer(const JammerEvent& evt) : evt_(evt) {}

bool Jammer::is_active(double t_s) const {
    return t_s >= evt_.t_s_on && t_s < evt_.t_s_off;
}

double Jammer::noise_power(const Vec3& missile_pos) const {
    const double r = (evt_.position - missile_pos).norm();
    if (r < 1.0) return 0.0;
    const double g_side = std::pow(10.0, evt_.g_side_db / 10.0);
    return evt_.erp_w * g_side / (r * r);
}

} // namespace lrasm
