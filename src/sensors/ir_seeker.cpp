#include "lrasm/sensors/ir_seeker.hpp"

#include <algorithm>
#include <cmath>

namespace lrasm {

namespace {

double bearing_to(const Vec3& from, const Vec3& to) {
    const double n = to.x - from.x;
    const double e = to.y - from.y;
    return std::atan2(e, n);
}

double missile_boresight(const RigidBodyState& m) {
    if (m.velocity.norm() < 1e-6) return 0.0;
    return std::atan2(m.velocity.y, m.velocity.x);
}

double off_boresight(double truth, double boresight) {
    double d = truth - boresight;
    while (d > kPi) d -= 2.0 * kPi;
    while (d < -kPi) d += 2.0 * kPi;
    return d;
}

double flare_intensity(double t_s, const FlareEvent& f) {
    if (t_s < f.t_s) return 0.0;
    return f.i_peak_w_sr * std::exp(-(t_s - f.t_s) / f.tau_burn_s);
}

} // namespace

IrSeeker::IrSeeker(const SensorConfig& cfg, std::uint64_t subsystem_seed)
    : cfg_(cfg), rng_(subsystem_seed) {}

IrMeasurement IrSeeker::step(const TruthScene& scene) {
    IrMeasurement out;
    if (scene.targets.empty()) return out;

    const Vec3 mpos = scene.missile.position;
    const double boresight = missile_boresight(scene.missile);
    const double fov_half = 0.5 * cfg_.ir_fov_rad;

    struct Src {
        Vec3 pos;
        double intensity;
        bool is_flare;
    };
    std::vector<Src> in_fov;

    // Target intrinsic intensity: from scenario we rely on FlareEvent.i_target_w_sr
    // when flares present; otherwise use a fixed 100 W/sr per target.
    double target_intrinsic = 100.0;
    if (!scene.active_flares.empty()) {
        target_intrinsic = scene.active_flares.front().i_target_w_sr;
    }

    for (const auto& t : scene.targets) {
        const double bt = bearing_to(mpos, t.position);
        if (std::fabs(off_boresight(bt, boresight)) <= fov_half) {
            in_fov.push_back({t.position, target_intrinsic, false});
        }
    }
    for (const auto& f : scene.active_flares) {
        const double bt = bearing_to(mpos, f.position);
        if (std::fabs(off_boresight(bt, boresight)) <= fov_half) {
            const double i = flare_intensity(scene.t_s, f);
            if (i > 1e-3) in_fov.push_back({f.position, i, true});
        }
    }

    if (in_fov.empty()) return out;

    // Compute discrimination. If any target has intensity * discriminator >= flare,
    // target wins. Otherwise, brightest source (usually flare) wins.
    double max_tgt_int = 0.0;
    double max_flare_int = 0.0;
    for (const auto& s : in_fov) {
        if (s.is_flare) {
            max_flare_int = std::max(max_flare_int, s.intensity);
        } else {
            max_tgt_int = std::max(max_tgt_int, s.intensity);
        }
    }

    const bool target_retained =
        (max_tgt_int * cfg_.ir_discriminator >= max_flare_int) && max_tgt_int > 0.0;

    Src chosen = in_fov.front();
    double best = -1.0;
    for (const auto& s : in_fov) {
        if (target_retained && s.is_flare) continue;
        if (!target_retained) {
            if (s.intensity > best) { chosen = s; best = s.intensity; }
        } else {
            if (!s.is_flare && s.intensity > best) { chosen = s; best = s.intensity; }
        }
    }

    out.tracking = true;
    out.locked_on_flare = chosen.is_flare;
    out.intensity_w_sr = chosen.intensity;
    const double bt = bearing_to(mpos, chosen.pos);
    out.bearing_rad = bt + rng_.normal(cfg_.ir_sigma_angle_rad);
    return out;
}

} // namespace lrasm
