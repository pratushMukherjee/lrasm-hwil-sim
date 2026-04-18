#include "lrasm/truth/scenario.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace lrasm {

using json = nlohmann::json;

static Vec3 read_vec3(const json& j, const char* key, Vec3 def = {0.0, 0.0, 0.0}) {
    if (!j.contains(key)) return def;
    const auto& arr = j.at(key);
    if (!arr.is_array() || arr.size() != 3) {
        std::ostringstream os;
        os << "scenario: expected 3-element array for '" << key << "'";
        throw std::runtime_error(os.str());
    }
    return Vec3{arr[0].get<double>(), arr[1].get<double>(), arr[2].get<double>()};
}

static double read_d(const json& j, const char* key, double def) {
    if (!j.contains(key)) return def;
    return j.at(key).get<double>();
}

Scenario load_scenario(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        throw std::runtime_error("scenario: cannot open file: " + path);
    }
    json j;
    try {
        ifs >> j;
    } catch (const std::exception& e) {
        throw std::runtime_error(std::string("scenario: JSON parse error: ") + e.what());
    }

    Scenario s;
    s.name = j.value("name", std::string{"unnamed"});
    s.seed = j.value("seed", std::uint64_t{0xA5A5A5A5A5A5A5A5ULL});
    s.duration_s = j.value("duration_s", 60.0);
    s.dt_s = j.value("dt_s", 0.01);

    // Missile.
    if (j.contains("missile")) {
        const auto& m = j.at("missile");
        s.missile_initial.position = read_vec3(m, "position");
        s.missile_initial.velocity = read_vec3(m, "velocity");
        s.missile_initial.orientation = Quat{}; // identity by default
        s.missile_initial.angular_velocity = read_vec3(m, "angular_velocity");
        s.missile_thrust_ned = read_vec3(m, "thrust_accel");
    }

    // Targets.
    if (j.contains("targets")) {
        for (const auto& t : j.at("targets")) {
            TargetShip ts;
            ts.name = t.value("name", std::string{"target"});
            ts.class_name = t.value("class", std::string{"destroyer"});
            ts.position = read_vec3(t, "position");
            ts.velocity = read_vec3(t, "velocity");
            ts.heading_rad = read_d(t, "heading_rad", 0.0);
            ts.rcs_override = read_d(t, "rcs_override", -1.0);
            s.targets.push_back(ts);
        }
    }

    // Chaff.
    if (j.contains("chaff")) {
        for (const auto& c : j.at("chaff")) {
            ChaffEvent e;
            e.t_s = read_d(c, "t_s", 0.0);
            e.position = read_vec3(c, "position");
            e.velocity = read_vec3(c, "velocity");
            e.sigma0_m2 = read_d(c, "sigma0_m2", 500.0);
            e.tau_rise_s = read_d(c, "tau_rise_s", 0.3);
            e.tau_bloom_s = read_d(c, "tau_bloom_s", 30.0);
            s.chaff.push_back(e);
        }
    }

    // Flares.
    if (j.contains("flares")) {
        for (const auto& f : j.at("flares")) {
            FlareEvent e;
            e.t_s = read_d(f, "t_s", 0.0);
            e.position = read_vec3(f, "position");
            e.velocity = read_vec3(f, "velocity");
            e.i_peak_w_sr = read_d(f, "i_peak_w_sr", 800.0);
            e.tau_burn_s = read_d(f, "tau_burn_s", 4.0);
            e.i_target_w_sr = read_d(f, "i_target_w_sr", 100.0);
            s.flares.push_back(e);
        }
    }

    // Jammers.
    if (j.contains("jammers")) {
        for (const auto& jm : j.at("jammers")) {
            JammerEvent e;
            e.t_s_on = read_d(jm, "t_s_on", 0.0);
            e.t_s_off = read_d(jm, "t_s_off", 1.0e9);
            e.erp_w = read_d(jm, "erp_w", 200.0);
            e.g_side_db = read_d(jm, "g_side_db", -15.0);
            e.position = read_vec3(jm, "position");
            e.deception = jm.value("deception", false);
            e.false_bearing_rad = read_d(jm, "false_bearing_rad", 0.0);
            e.false_range_m = read_d(jm, "false_range_m", 0.0);
            s.jammers.push_back(e);
        }
    }

    // GPS denial.
    if (j.contains("gps_denial")) {
        for (const auto& g : j.at("gps_denial")) {
            GpsDenyWindow w;
            w.t_s_on = read_d(g, "t_s_on", 0.0);
            w.t_s_off = read_d(g, "t_s_off", 0.0);
            s.gps_denial.push_back(w);
        }
    }

    // Sensor overrides.
    if (j.contains("sensors")) {
        const auto& sc = j.at("sensors");
        s.sensors.rf_pt_w = read_d(sc, "rf_pt_w", s.sensors.rf_pt_w);
        s.sensors.rf_theta3db_rad = read_d(sc, "rf_theta3db_rad", s.sensors.rf_theta3db_rad);
        s.sensors.rf_sigma_angle_rad = read_d(sc, "rf_sigma_angle_rad", s.sensors.rf_sigma_angle_rad);
        s.sensors.rf_n0 = read_d(sc, "rf_n0", s.sensors.rf_n0);
        s.sensors.rf_freq_hz = read_d(sc, "rf_freq_hz", s.sensors.rf_freq_hz);
        s.sensors.ir_fov_rad = read_d(sc, "ir_fov_rad", s.sensors.ir_fov_rad);
        s.sensors.ir_sigma_angle_rad = read_d(sc, "ir_sigma_angle_rad", s.sensors.ir_sigma_angle_rad);
        s.sensors.ir_discriminator = read_d(sc, "ir_discriminator", s.sensors.ir_discriminator);
        s.sensors.ir_base_noise_w_sr = read_d(sc, "ir_base_noise_w_sr", s.sensors.ir_base_noise_w_sr);
        s.sensors.gps_sigma_h_m = read_d(sc, "gps_sigma_h_m", s.sensors.gps_sigma_h_m);
        s.sensors.gps_sigma_v_m = read_d(sc, "gps_sigma_v_m", s.sensors.gps_sigma_v_m);
        s.sensors.imu_accel_sigma_ms2 = read_d(sc, "imu_accel_sigma_ms2", s.sensors.imu_accel_sigma_ms2);
        s.sensors.imu_accel_bias0_ms2 = read_d(sc, "imu_accel_bias0_ms2", s.sensors.imu_accel_bias0_ms2);
        s.sensors.imu_accel_rw_sigma = read_d(sc, "imu_accel_rw_sigma", s.sensors.imu_accel_rw_sigma);
        s.sensors.imu_gyro_sigma_rads = read_d(sc, "imu_gyro_sigma_rads", s.sensors.imu_gyro_sigma_rads);
        s.sensors.imu_gyro_bias0_rads = read_d(sc, "imu_gyro_bias0_rads", s.sensors.imu_gyro_bias0_rads);
        s.sensors.imu_gyro_rw_sigma = read_d(sc, "imu_gyro_rw_sigma", s.sensors.imu_gyro_rw_sigma);
    }

    if (j.contains("expected_miss_m")) {
        s.expected_miss_m = j.at("expected_miss_m").get<double>();
    }
    if (j.contains("miss_tolerance_m")) {
        s.miss_tolerance_m = j.at("miss_tolerance_m").get<double>();
    }

    return s;
}

} // namespace lrasm
