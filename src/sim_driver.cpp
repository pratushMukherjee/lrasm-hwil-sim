#include "lrasm/sim_driver.hpp"

#include <algorithm>
#include <cstring>

#include "lrasm/countermeasures/chaff_cloud.hpp"
#include "lrasm/countermeasures/flare.hpp"
#include "lrasm/countermeasures/jammer.hpp"
#include "lrasm/scheduler.hpp"
#include "lrasm/truth/rigid_body.hpp"

namespace lrasm {

namespace {

bool in_any_denial_window(double t_s, const std::vector<GpsDenyWindow>& wins) {
    for (const auto& w : wins) {
        if (t_s >= w.t_s_on && t_s < w.t_s_off) return true;
    }
    return false;
}

} // namespace

SimResult run_scenario(const Scenario& sc, IClock& clock, BinaryLogger* logger,
                       std::function<void(const TelemetryRecord&)> per_step) {
    SimResult res;

    // Truth state.
    RigidBodyState missile = sc.missile_initial;

    // Subsystem-seeded sensors for determinism.
    RfSeeker rf(sc.sensors, sc.seed + 1);
    IrSeeker ir(sc.sensors, sc.seed + 2);
    Gps gps(sc.sensors, sc.seed + 3);
    Imu imu(sc.sensors, sc.seed + 4);

    // Countermeasure objects (precompute).
    std::vector<ChaffCloud> chaff_objs;
    chaff_objs.reserve(sc.chaff.size());
    for (const auto& c : sc.chaff) chaff_objs.emplace_back(c);

    std::vector<Flare> flare_objs;
    flare_objs.reserve(sc.flares.size());
    for (const auto& f : sc.flares) flare_objs.emplace_back(f);

    std::vector<Jammer> jammer_objs;
    jammer_objs.reserve(sc.jammers.size());
    for (const auto& j : sc.jammers) jammer_objs.emplace_back(j);

    const double dt = sc.dt_s;
    const std::uint64_t n_steps =
        static_cast<std::uint64_t>(sc.duration_s / dt + 0.5);

    const NanosecondsRep start_ns = clock.now_ns();

    for (std::uint64_t i = 0; i < n_steps; ++i) {
        const double t_s = static_cast<double>(i) * dt;

        // Advance targets linearly.
        std::vector<TargetShip> targets = sc.targets;
        for (auto& t : targets) t.position += t.velocity * t_s;

        // Collect active countermeasures.
        TruthScene scene;
        scene.t_s = t_s;
        scene.missile = missile;
        scene.targets = targets;
        for (const auto& c : chaff_objs) {
            if (c.is_active(t_s)) {
                ChaffEvent snap = c.event();
                snap.position = c.position(t_s);
                scene.active_chaff.push_back(snap);
            }
        }
        for (const auto& f : flare_objs) {
            if (f.is_active(t_s)) {
                FlareEvent snap = f.event();
                snap.position = f.position(t_s);
                scene.active_flares.push_back(snap);
            }
        }
        for (const auto& j : jammer_objs) {
            if (j.is_active(t_s)) scene.active_jammers.push_back(j.event());
        }
        scene.gps_denied = in_any_denial_window(t_s, sc.gps_denial);

        // Run sensors.
        RfMeasurement rfm = rf.step(scene);
        IrMeasurement irm = ir.step(scene);
        GpsMeasurement gpsm = gps.step(scene);
        // IMU consumes thrust accel as body accel (body == NED for this simple model).
        imu.step(sc.missile_thrust_ned, missile.angular_velocity, dt);

        // Simple proportional guidance toward RF track if any; else coast.
        Vec3 cmd_accel = sc.missile_thrust_ned;
        if (rfm.tracking && !targets.empty()) {
            // Compute LOS to track centroid in NED horizontal.
            const double los_x = std::cos(rfm.bearing_rad);
            const double los_y = std::sin(rfm.bearing_rad);
            const double speed = missile.velocity.norm();
            // Steer velocity toward LOS: lateral accel = 5g * (desired_dir - current_dir).
            if (speed > 1.0) {
                const double cur_x = missile.velocity.x / speed;
                const double cur_y = missile.velocity.y / speed;
                const double kx = 5.0 * 9.81 * (los_x - cur_x);
                const double ky = 5.0 * 9.81 * (los_y - cur_y);
                cmd_accel = Vec3{sc.missile_thrust_ned.x + kx,
                                  sc.missile_thrust_ned.y + ky,
                                  sc.missile_thrust_ned.z};
            }
        }

        // Integrate missile.
        integrate_rigid_body(missile, cmd_accel, dt);

        // Track closest approach to first target.
        if (!targets.empty()) {
            const double d = distance_3d(missile.position, targets.front().position);
            if (d < res.closest_approach_m) res.closest_approach_m = d;
        }

        // Build telemetry record.
        TelemetryRecord rec;
        rec.t_ns = static_cast<std::uint64_t>(
            static_cast<double>(i) * dt * 1.0e9 + 0.5);
        rec.step = static_cast<std::uint32_t>(i);
        rec.flags = 0;
        if (gpsm.valid) rec.flags |= 0x01u;
        if (rfm.tracking) rec.flags |= 0x02u;
        if (irm.tracking) rec.flags |= 0x04u;
        if (!scene.active_jammers.empty()) rec.flags |= 0x08u;
        if (!scene.active_chaff.empty()) rec.flags |= 0x10u;
        if (!scene.active_flares.empty()) rec.flags |= 0x20u;
        rec.truth_pos[0] = missile.position.x;
        rec.truth_pos[1] = missile.position.y;
        rec.truth_pos[2] = missile.position.z;
        rec.truth_vel[0] = missile.velocity.x;
        rec.truth_vel[1] = missile.velocity.y;
        rec.truth_vel[2] = missile.velocity.z;
        if (!targets.empty()) {
            rec.target_pos[0] = targets.front().position.x;
            rec.target_pos[1] = targets.front().position.y;
            rec.target_pos[2] = targets.front().position.z;
        }
        rec.rf_bearing = rfm.bearing_rad;
        rec.ir_bearing = irm.bearing_rad;

        if (logger != nullptr) logger->write(rec);
        if (per_step) per_step(rec);

        ++res.steps;

        // Advance the clock by one tick.
        clock.sleep_until_ns(start_ns + static_cast<NanosecondsRep>(
                                            (static_cast<double>(i + 1)) * dt * 1.0e9));
    }

    res.duration_s = sc.duration_s;
    return res;
}

} // namespace lrasm
