#include <gtest/gtest.h>

#include "lrasm/countermeasures/flare.hpp"

using namespace lrasm;

static FlareEvent make_flare() {
    FlareEvent e;
    e.t_s = 0.0;
    e.position = Vec3{0, 0, 0};
    e.velocity = Vec3{0, 10, 0};
    e.i_peak_w_sr = 800.0;
    e.tau_burn_s = 4.0;
    e.i_target_w_sr = 100.0;
    return e;
}

TEST(Flare, ZeroBeforeDeploy) {
    Flare f(make_flare());
    EXPECT_DOUBLE_EQ(f.intensity_w_sr(-0.5), 0.0);
    EXPECT_FALSE(f.is_active(-0.5));
}

TEST(Flare, PeakAtDeployTime) {
    Flare f(make_flare());
    EXPECT_NEAR(f.intensity_w_sr(0.0), 800.0, 1e-9);
}

TEST(Flare, DecaysExponentially) {
    Flare f(make_flare());
    double i0 = f.intensity_w_sr(0.0);
    double i4 = f.intensity_w_sr(4.0);
    // e-folds after 1 tau
    EXPECT_NEAR(i4 / i0, std::exp(-1.0), 1e-9);
}

TEST(Flare, PositionDrifts) {
    Flare f(make_flare());
    Vec3 p = f.position(2.0);
    EXPECT_NEAR(p.y, 20.0, 1e-9);
}

TEST(Flare, InactiveWhenBelowThreshold) {
    Flare f(make_flare());
    EXPECT_TRUE(f.is_active(2.0));
    EXPECT_FALSE(f.is_active(100.0));
}
