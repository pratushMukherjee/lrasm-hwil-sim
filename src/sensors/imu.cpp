#include "lrasm/sensors/imu.hpp"

#include <cmath>

namespace lrasm {

Imu::Imu(const SensorConfig& cfg, std::uint64_t subsystem_seed)
    : cfg_(cfg), rng_(subsystem_seed),
      accel_bias_{cfg.imu_accel_bias0_ms2, cfg.imu_accel_bias0_ms2, cfg.imu_accel_bias0_ms2},
      gyro_bias_{cfg.imu_gyro_bias0_rads, cfg.imu_gyro_bias0_rads, cfg.imu_gyro_bias0_rads} {}

ImuMeasurement Imu::step(const Vec3& truth_accel_body, const Vec3& truth_gyro_body,
                         double dt_s) {
    // Random walk bias: bias += N(0, sigma_w * sqrt(dt)).
    const double sqrt_dt = std::sqrt(std::max(dt_s, 0.0));

    accel_bias_.x += rng_.normal(cfg_.imu_accel_rw_sigma * sqrt_dt);
    accel_bias_.y += rng_.normal(cfg_.imu_accel_rw_sigma * sqrt_dt);
    accel_bias_.z += rng_.normal(cfg_.imu_accel_rw_sigma * sqrt_dt);

    gyro_bias_.x += rng_.normal(cfg_.imu_gyro_rw_sigma * sqrt_dt);
    gyro_bias_.y += rng_.normal(cfg_.imu_gyro_rw_sigma * sqrt_dt);
    gyro_bias_.z += rng_.normal(cfg_.imu_gyro_rw_sigma * sqrt_dt);

    ImuMeasurement m;
    m.accel_ms2.x = truth_accel_body.x + accel_bias_.x + rng_.normal(cfg_.imu_accel_sigma_ms2);
    m.accel_ms2.y = truth_accel_body.y + accel_bias_.y + rng_.normal(cfg_.imu_accel_sigma_ms2);
    m.accel_ms2.z = truth_accel_body.z + accel_bias_.z + rng_.normal(cfg_.imu_accel_sigma_ms2);

    m.gyro_rads.x = truth_gyro_body.x + gyro_bias_.x + rng_.normal(cfg_.imu_gyro_sigma_rads);
    m.gyro_rads.y = truth_gyro_body.y + gyro_bias_.y + rng_.normal(cfg_.imu_gyro_sigma_rads);
    m.gyro_rads.z = truth_gyro_body.z + gyro_bias_.z + rng_.normal(cfg_.imu_gyro_sigma_rads);

    return m;
}

} // namespace lrasm
