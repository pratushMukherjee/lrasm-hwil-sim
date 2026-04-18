#include <gtest/gtest.h>

#include "lrasm/countermeasures/chaff_cloud.hpp"

using namespace lrasm;

static ChaffEvent make_event() {
    ChaffEvent e;
    e.t_s = 0.0;
    e.position = Vec3{100, 0, 0};
    e.velocity = Vec3{0, 5, 0};
    e.sigma0_m2 = 500.0;
    e.tau_rise_s = 0.3;
    e.tau_bloom_s = 30.0;
    return e;
}

TEST(ChaffCloud, ZeroBeforeDeploy) {
    ChaffCloud c(make_event());
    EXPECT_DOUBLE_EQ(c.rcs_m2(-0.1), 0.0);
    EXPECT_FALSE(c.is_active(-0.1));
}

TEST(ChaffCloud, RisesToNearPeak) {
    ChaffCloud c(make_event());
    double r = c.rcs_m2(1.5);
    EXPECT_GT(r, 100.0);
    EXPECT_LT(r, 500.0);
}

TEST(ChaffCloud, BloomsDownAfterPeak) {
    ChaffCloud c(make_event());
    double r_peak = c.rcs_m2(1.5);
    double r_late = c.rcs_m2(60.0);
    EXPECT_LT(r_late, r_peak);
}

TEST(ChaffCloud, PositionDrifts) {
    ChaffCloud c(make_event());
    Vec3 p0 = c.position(0.0);
    Vec3 p1 = c.position(10.0);
    EXPECT_NEAR(p1.y - p0.y, 50.0, 1e-9);
}

TEST(ChaffCloud, ActivityBooleanMatchesRcs) {
    ChaffCloud c(make_event());
    EXPECT_TRUE(c.is_active(5.0));
    // Eventually falls below 1 m^2 threshold.
    EXPECT_FALSE(c.is_active(1000.0));
}
