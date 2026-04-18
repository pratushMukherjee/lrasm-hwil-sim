#include <gtest/gtest.h>

#include "lrasm/countermeasures/jammer.hpp"

using namespace lrasm;

TEST(Jammer, InactiveOutsideWindow) {
    JammerEvent e;
    e.t_s_on = 10.0;
    e.t_s_off = 20.0;
    Jammer j(e);
    EXPECT_FALSE(j.is_active(5.0));
    EXPECT_TRUE(j.is_active(15.0));
    EXPECT_FALSE(j.is_active(25.0));
}

TEST(Jammer, NoisePowerFallsWithDistance) {
    JammerEvent e;
    e.t_s_on = 0.0;
    e.t_s_off = 100.0;
    e.erp_w = 1000.0;
    e.g_side_db = -10.0;
    e.position = Vec3{0, 0, 0};
    Jammer j(e);
    double n1 = j.noise_power(Vec3{100, 0, 0});
    double n2 = j.noise_power(Vec3{200, 0, 0});
    EXPECT_GT(n1, n2);
    EXPECT_NEAR(n2 / n1, 0.25, 1e-6); // 1/r^2 halving r -> quarter power
}

TEST(Jammer, NoisePowerZeroAtZeroDistance) {
    JammerEvent e;
    e.position = Vec3{0, 0, 0};
    e.erp_w = 100.0;
    e.g_side_db = 0.0;
    Jammer j(e);
    double n = j.noise_power(Vec3{0.1, 0, 0});
    EXPECT_EQ(n, 0.0); // guarded by r<1.0 cutoff
}

TEST(Jammer, DeceptionFlagStored) {
    JammerEvent e;
    e.deception = true;
    Jammer j(e);
    EXPECT_TRUE(j.event().deception);
}
