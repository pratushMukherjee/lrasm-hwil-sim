#include <gtest/gtest.h>

#include <cmath>

#include "lrasm/sensors/i_sensor.hpp"
#include "lrasm/sensors/rf_seeker.hpp"

using namespace lrasm;

static TruthScene make_simple_scene(const Vec3& missile_pos = {0, 0, -100},
                                    const Vec3& missile_vel = {250, 0, 0}) {
    TruthScene s;
    s.t_s = 0.0;
    s.missile.position = missile_pos;
    s.missile.velocity = missile_vel;

    TargetShip ts;
    ts.name = "t";
    ts.class_name = "destroyer";
    ts.position = Vec3{8000, 0, 0};
    ts.velocity = Vec3{0, 0, 0};
    ts.heading_rad = 1.5708;
    s.targets.push_back(ts);
    return s;
}

TEST(RfSeeker, TracksBeamCenteredTarget) {
    SensorConfig cfg;
    RfSeeker seeker(cfg, 1);
    auto scene = make_simple_scene();
    auto m = seeker.step(scene);
    EXPECT_TRUE(m.tracking);
    EXPECT_NEAR(m.bearing_rad, 0.0, 0.01);
    EXPECT_GT(m.range_m, 7990.0);
    EXPECT_LT(m.range_m, 8010.0);
}

TEST(RfSeeker, NoTargetsMeansNoTrack) {
    SensorConfig cfg;
    RfSeeker seeker(cfg, 1);
    TruthScene s;
    s.missile.velocity = Vec3{250, 0, 0};
    auto m = seeker.step(s);
    EXPECT_FALSE(m.tracking);
}

TEST(RfSeeker, RcsLookupBeamAspectHighest) {
    const double r0 = RfSeeker::lookup_rcs_m2("destroyer", 0.0);
    const double r90 = RfSeeker::lookup_rcs_m2("destroyer", 90.0);
    const double r180 = RfSeeker::lookup_rcs_m2("destroyer", 180.0);
    EXPECT_GT(r90, r0);
    EXPECT_GT(r90, r180);
}

TEST(RfSeeker, OutOfBeamNotTracked) {
    SensorConfig cfg;
    RfSeeker seeker(cfg, 1);
    auto scene = make_simple_scene();
    // Place target 90 deg off missile heading.
    scene.targets.front().position = Vec3{0, 8000, 0};
    auto m = seeker.step(scene);
    EXPECT_FALSE(m.tracking);
}

TEST(RfSeeker, ChaffPullsCentroid) {
    SensorConfig cfg;
    RfSeeker seeker(cfg, 1);
    auto scene = make_simple_scene();
    // Original target bearing ≈ 0; add chaff offset slightly in-beam with huge RCS.
    ChaffEvent c;
    c.t_s = -1.0; // already active at t=0
    c.position = Vec3{8000, 40, 0}; // small y offset
    c.velocity = Vec3{0, 0, 0};
    c.sigma0_m2 = 1.0e6;
    c.tau_rise_s = 0.001;
    c.tau_bloom_s = 1e6;
    scene.active_chaff.push_back(c);
    scene.t_s = 1.0;
    auto m = seeker.step(scene);
    EXPECT_TRUE(m.tracking);
    // Centroid should be pulled toward +y (positive bearing).
    EXPECT_GT(m.bearing_rad, 0.0);
}

TEST(RfSeeker, DeterministicWithSameSeed) {
    SensorConfig cfg;
    auto s1 = make_simple_scene();
    auto s2 = make_simple_scene();
    RfSeeker a(cfg, 1234);
    RfSeeker b(cfg, 1234);
    for (int i = 0; i < 20; ++i) {
        s1.t_s = 0.01 * i;
        s2.t_s = 0.01 * i;
        auto ma = a.step(s1);
        auto mb = b.step(s2);
        EXPECT_EQ(ma.tracking, mb.tracking);
        if (ma.tracking) {
            EXPECT_DOUBLE_EQ(ma.bearing_rad, mb.bearing_rad);
        }
    }
}

TEST(RfSeeker, NoiseJammerRaisesNoiseFloor) {
    SensorConfig cfg;
    RfSeeker seeker(cfg, 1);
    auto scene = make_simple_scene();
    JammerEvent j;
    j.t_s_on = -1; j.t_s_off = 1e6;
    j.erp_w = 1.0e12;
    j.g_side_db = 0.0;
    j.position = scene.targets.front().position;
    j.deception = false;
    scene.active_jammers.push_back(j);
    auto m = seeker.step(scene);
    // Massive jammer should drop SNR below threshold, losing track.
    EXPECT_FALSE(m.tracking);
}
