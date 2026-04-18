#include <gtest/gtest.h>

#include <cmath>

#include "lrasm/sensors/gps.hpp"
#include "lrasm/sensors/i_sensor.hpp"

using namespace lrasm;

static TruthScene make_gps_scene(bool denied = false) {
    TruthScene s;
    s.missile.position = Vec3{1000, 500, -200};
    s.gps_denied = denied;
    return s;
}

TEST(Gps, NoFixWhenDenied) {
    SensorConfig cfg;
    Gps gps(cfg, 2);
    auto m = gps.step(make_gps_scene(true));
    EXPECT_FALSE(m.valid);
}

TEST(Gps, ValidWhenNotDenied) {
    SensorConfig cfg;
    Gps gps(cfg, 2);
    auto m = gps.step(make_gps_scene(false));
    EXPECT_TRUE(m.valid);
}

TEST(Gps, NoiseSigmaApproxMatched) {
    SensorConfig cfg;
    cfg.gps_sigma_h_m = 3.0;
    cfg.gps_sigma_v_m = 5.0;
    Gps gps(cfg, 2);

    double sx = 0, sy = 0, sz = 0;
    double sxx = 0, syy = 0, szz = 0;
    const int n = 5000;
    for (int i = 0; i < n; ++i) {
        auto m = gps.step(make_gps_scene(false));
        const double dx = m.position.x - 1000.0;
        const double dy = m.position.y - 500.0;
        const double dz = m.position.z - (-200.0);
        sx += dx; sy += dy; sz += dz;
        sxx += dx * dx; syy += dy * dy; szz += dz * dz;
    }
    const double mx = sx / n, my = sy / n, mz = sz / n;
    EXPECT_NEAR(mx, 0.0, 0.3);
    EXPECT_NEAR(my, 0.0, 0.3);
    EXPECT_NEAR(mz, 0.0, 0.5);
    EXPECT_NEAR(std::sqrt(sxx / n), 3.0, 0.2);
    EXPECT_NEAR(std::sqrt(syy / n), 3.0, 0.2);
    EXPECT_NEAR(std::sqrt(szz / n), 5.0, 0.3);
}

TEST(Gps, Deterministic) {
    SensorConfig cfg;
    Gps a(cfg, 7);
    Gps b(cfg, 7);
    for (int i = 0; i < 50; ++i) {
        auto ma = a.step(make_gps_scene(false));
        auto mb = b.step(make_gps_scene(false));
        EXPECT_DOUBLE_EQ(ma.position.x, mb.position.x);
        EXPECT_DOUBLE_EQ(ma.position.y, mb.position.y);
        EXPECT_DOUBLE_EQ(ma.position.z, mb.position.z);
    }
}
