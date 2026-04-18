#include "lrasm/sensors/rf_seeker.hpp"

#include <algorithm>
#include <cmath>

namespace lrasm {

namespace {

// Bearing from "from" to "to" in NED: atan2(east, north). No pitch/roll.
double bearing_to(const Vec3& from, const Vec3& to) {
    const double n = to.x - from.x;
    const double e = to.y - from.y;
    return std::atan2(e, n);
}

double range_to(const Vec3& from, const Vec3& to) {
    return (to - from).norm();
}

double off_boresight(double bearing_truth, double boresight) {
    double d = bearing_truth - boresight;
    while (d > kPi) d -= 2.0 * kPi;
    while (d < -kPi) d += 2.0 * kPi;
    return d;
}

// Missile heading from velocity vector (planar).
double missile_boresight(const RigidBodyState& m) {
    if (m.velocity.norm() < 1e-6) return 0.0;
    return std::atan2(m.velocity.y, m.velocity.x);
}

double chaff_rcs(double t_s, const ChaffEvent& c) {
    if (t_s < c.t_s) return 0.0;
    const double tau = t_s - c.t_s;
    const double rise = 1.0 - std::exp(-tau / c.tau_rise_s);
    const double bloom = std::exp(-tau / c.tau_bloom_s);
    return c.sigma0_m2 * rise * bloom;
}

} // namespace

RfSeeker::RfSeeker(const SensorConfig& cfg, std::uint64_t subsystem_seed)
    : cfg_(cfg), rng_(subsystem_seed) {}

double RfSeeker::lookup_rcs_m2(const std::string& class_name, double aspect_deg) {
    // Simple piecewise curves peaking at beam aspect (90 deg), valley at nose/tail.
    double a = std::fabs(aspect_deg);
    while (a > 180.0) a -= 360.0;
    a = std::fabs(a);

    double peak_m2 = 0.0;
    double nose_m2 = 0.0;
    if (class_name == "destroyer") {
        peak_m2 = 15000.0;
        nose_m2 = 2500.0;
    } else if (class_name == "frigate") {
        peak_m2 = 8000.0;
        nose_m2 = 1200.0;
    } else if (class_name == "patrol_boat") {
        peak_m2 = 1200.0;
        nose_m2 = 200.0;
    } else {
        peak_m2 = 5000.0;
        nose_m2 = 800.0;
    }

    // Cosine interpolation: 0deg -> nose, 90deg -> peak, 180deg -> nose.
    const double w = 0.5 - 0.5 * std::cos(2.0 * a * kPi / 180.0);
    return nose_m2 + (peak_m2 - nose_m2) * w;
}

RfMeasurement RfSeeker::step(const TruthScene& scene) {
    RfMeasurement out;
    if (scene.targets.empty()) return out;

    const Vec3 mpos = scene.missile.position;
    const double boresight = missile_boresight(scene.missile);

    // Collect all scatterers: each target + each active chaff cloud.
    struct Scatterer {
        Vec3 pos;
        double rcs;
    };
    std::vector<Scatterer> s;
    s.reserve(scene.targets.size() + scene.active_chaff.size());

    for (const auto& t : scene.targets) {
        const double bt = bearing_to(mpos, t.position);
        const double aspect_deg = (bt - t.heading_rad) * 180.0 / kPi;
        double rcs = t.rcs_override > 0.0 ? t.rcs_override
                                          : lookup_rcs_m2(t.class_name, aspect_deg);
        s.push_back({t.position, rcs});
    }
    for (const auto& c : scene.active_chaff) {
        const double r = chaff_rcs(scene.t_s, c);
        if (r > 1e-3) s.push_back({c.position, r});
    }

    // Filter to those within the 3dB antenna pattern of boresight.
    double num_bearing_weight = 0.0;
    double denom_rcs = 0.0;
    double range_primary = 0.0;
    double rcs_primary = 0.0;
    double gain_primary = 0.0;

    for (const auto& sc : s) {
        const double bt = bearing_to(mpos, sc.pos);
        const double alpha = off_boresight(bt, boresight);
        // Restrict to +/- 3*theta3db for numerical sanity.
        if (std::fabs(alpha) > 3.0 * cfg_.rf_theta3db_rad) continue;
        const double g = std::exp(-2.77 * (alpha / cfg_.rf_theta3db_rad) *
                                  (alpha / cfg_.rf_theta3db_rad));
        const double effective = g * g * sc.rcs;
        num_bearing_weight += bt * effective;
        denom_rcs += effective;
        if (effective > rcs_primary) {
            rcs_primary = effective;
            range_primary = range_to(mpos, sc.pos);
            gain_primary = g;
        }
    }

    if (denom_rcs < 1e-12 || range_primary < 1e-6) {
        return out;
    }

    // Centroid bearing.
    const double bearing_centroid = num_bearing_weight / denom_rcs;

    // SNR using primary contributor (dominant scatterer).
    double n0 = cfg_.rf_n0;

    // Add noise jammer contribution.
    for (const auto& jm : scene.active_jammers) {
        if (jm.deception) continue;
        const double r_j = range_to(mpos, jm.position);
        if (r_j < 1.0) continue;
        const double g_side = std::pow(10.0, jm.g_side_db / 10.0);
        n0 += jm.erp_w * g_side / (r_j * r_j);
    }

    const double r4 = range_primary * range_primary * range_primary * range_primary;
    const double snr = cfg_.rf_pt_w * gain_primary * gain_primary * rcs_primary / (r4 * n0);
    if (snr < 1.0) {
        out.tracking = false;
        return out;
    }

    // Bearing noise.
    const double sigma_b = cfg_.rf_sigma_angle_rad / std::sqrt(snr);
    double bearing_meas = bearing_centroid + rng_.normal(sigma_b);

    // Deception jammer injects false bearing offset.
    for (const auto& jm : scene.active_jammers) {
        if (!jm.deception) continue;
        // Only capture seeker if deception jammer is within beam.
        const double b_j = bearing_to(mpos, jm.position);
        if (std::fabs(off_boresight(b_j, boresight)) > cfg_.rf_theta3db_rad) continue;
        bearing_meas = jm.false_bearing_rad;
    }

    out.tracking = true;
    out.bearing_rad = bearing_meas;
    out.range_m = range_primary;
    out.snr_db = 10.0 * std::log10(snr);
    out.rcs_m2 = rcs_primary;
    return out;
}

} // namespace lrasm
