#include <gtest/gtest.h>

#include <cmath>

#include "lrasm/sensors/imu.hpp"

using namespace lrasm;

TEST(Imu, ZeroInputProducesOnlyBiasAndNoise) {
    SensorConfig cfg;
    cfg.imu_accel_sigma_ms2 = 0.0;
    cfg.imu_accel_rw_sigma = 0.0;
    cfg.imu_accel_bias0_ms2 = 0.1;
    cfg.imu_gyro_sigma_rads = 0.0;
    cfg.imu_gyro_rw_sigma = 0.0;
    cfg.imu_gyro_bias0_rads = 0.02;

    Imu imu(cfg, 3);
    auto m = imu.step({0, 0, 0}, {0, 0, 0}, 0.01);
    EXPECT_NEAR(m.accel_ms2.x, 0.1, 1e-12);
    EXPECT_NEAR(m.gyro_rads.x, 0.02, 1e-12);
}

TEST(Imu, TruthPlusMeasurementSums) {
    SensorConfig cfg;
    cfg.imu_accel_sigma_ms2 = 0.0;
    cfg.imu_accel_rw_sigma = 0.0;
    cfg.imu_gyro_sigma_rads = 0.0;
    cfg.imu_gyro_rw_sigma = 0.0;

    Imu imu(cfg, 3);
    auto m = imu.step({1.5, 0, 0}, {0.1, 0, 0}, 0.01);
    EXPECT_NEAR(m.accel_ms2.x, 1.5, 1e-12);
    EXPECT_NEAR(m.gyro_rads.x, 0.1, 1e-12);
}

TEST(Imu, BiasRandomWalkDrifts) {
    SensorConfig cfg;
    cfg.imu_accel_sigma_ms2 = 0.0;
    cfg.imu_accel_rw_sigma = 0.1;
    Imu imu(cfg, 3);
    Vec3 b0 = imu.accel_bias();
    for (int i = 0; i < 100; ++i) {
        imu.step({0, 0, 0}, {0, 0, 0}, 0.01);
    }
    Vec3 b1 = imu.accel_bias();
    double delta = (b1 - b0).norm();
    EXPECT_GT(delta, 1e-6);
}

TEST(Imu, Deterministic) {
    SensorConfig cfg;
    Imu a(cfg, 10);
    Imu b(cfg, 10);
    for (int i = 0; i < 50; ++i) {
        auto ma = a.step({1, 0, 0}, {0, 0, 0}, 0.01);
        auto mb = b.step({1, 0, 0}, {0, 0, 0}, 0.01);
        EXPECT_DOUBLE_EQ(ma.accel_ms2.x, mb.accel_ms2.x);
        EXPECT_DOUBLE_EQ(ma.gyro_rads.x, mb.gyro_rads.x);
    }
}

TEST(Imu, AccelNoiseScalesWithSigma) {
    SensorConfig cfg;
    cfg.imu_accel_sigma_ms2 = 2.0;
    cfg.imu_accel_rw_sigma = 0.0;
    Imu imu(cfg, 3);
    double sq = 0.0;
    const int n = 2000;
    for (int i = 0; i < n; ++i) {
        auto m = imu.step({0, 0, 0}, {0, 0, 0}, 0.01);
        sq += m.accel_ms2.x * m.accel_ms2.x;
    }
    EXPECT_NEAR(std::sqrt(sq / n), 2.0, 0.15);
}
