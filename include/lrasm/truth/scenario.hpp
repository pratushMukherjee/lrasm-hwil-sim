#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "lrasm/truth/rigid_body.hpp"
#include "lrasm/util/vec3.hpp"

namespace lrasm {

struct TargetShip {
    std::string name;
    std::string class_name; // "destroyer", "frigate", "patrol_boat"
    Vec3 position;
    Vec3 velocity;
    double heading_rad{0.0};
    double rcs_override{-1.0}; // if > 0, use this fixed RCS instead of RCS table lookup
};

struct ChaffEvent {
    double t_s{0.0};
    Vec3 position;       // deploy position (NED)
    Vec3 velocity;       // drift velocity
    double sigma0_m2{500.0};
    double tau_rise_s{0.3};
    double tau_bloom_s{30.0};
};

struct FlareEvent {
    double t_s{0.0};
    Vec3 position;
    Vec3 velocity;
    double i_peak_w_sr{800.0};
    double tau_burn_s{4.0};
    double i_target_w_sr{100.0}; // intrinsic target IR signature
};

struct JammerEvent {
    double t_s_on{0.0};
    double t_s_off{1.0e9};
    double erp_w{200.0};
    double g_side_db{-15.0};
    Vec3 position;
    bool deception{false};
    double false_bearing_rad{0.0};
    double false_range_m{0.0};
};

struct GpsDenyWindow {
    double t_s_on{0.0};
    double t_s_off{0.0};
};

struct SensorConfig {
    // RF monopulse.
    double rf_pt_w{2500.0};
    double rf_theta3db_rad{0.0523599}; // 3 deg
    double rf_sigma_angle_rad{0.00174533}; // 0.1 deg per sqrt(SNR)
    double rf_n0{1e-18};
    double rf_freq_hz{10.0e9};

    // IR seeker.
    double ir_fov_rad{0.1745};
    double ir_sigma_angle_rad{0.00174533};
    double ir_discriminator{2.0};
    double ir_base_noise_w_sr{5.0};

    // GPS.
    double gps_sigma_h_m{3.0};
    double gps_sigma_v_m{5.0};

    // IMU.
    double imu_accel_sigma_ms2{0.01};
    double imu_accel_bias0_ms2{0.0};
    double imu_accel_rw_sigma{0.0005};
    double imu_gyro_sigma_rads{0.001};
    double imu_gyro_bias0_rads{0.0};
    double imu_gyro_rw_sigma{0.00005};
};

struct Scenario {
    std::string name;
    std::uint64_t seed{0xA5A5A5A5A5A5A5A5ULL};
    double duration_s{60.0};
    double dt_s{0.01};

    RigidBodyState missile_initial{};
    Vec3 missile_thrust_ned{0.0, 0.0, 0.0}; // constant accel (simple)

    std::vector<TargetShip> targets;
    std::vector<ChaffEvent> chaff;
    std::vector<FlareEvent> flares;
    std::vector<JammerEvent> jammers;
    std::vector<GpsDenyWindow> gps_denial;

    SensorConfig sensors;

    // Miss-distance pass criterion for regression tests.
    std::optional<double> expected_miss_m;
    std::optional<double> miss_tolerance_m;
};

// Load scenario from JSON file. Throws std::runtime_error on malformed input.
Scenario load_scenario(const std::string& path);

} // namespace lrasm
