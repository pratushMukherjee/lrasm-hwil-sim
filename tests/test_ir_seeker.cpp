#include <gtest/gtest.h>

#include "lrasm/sensors/i_sensor.hpp"
#include "lrasm/sensors/ir_seeker.hpp"

using namespace lrasm;

static TruthScene make_ir_scene() {
    TruthScene s;
    s.t_s = 0.0;
    s.missile.position = Vec3{0, 0, -50};
    s.missile.velocity = Vec3{200, 0, 0};
    TargetShip ts;
    ts.name = "t";
    ts.class_name = "patrol_boat";
    ts.position = Vec3{5000, 0, 0};
    s.targets.push_back(ts);
    return s;
}

TEST(IrSeeker, TracksTargetWithoutFlare) {
    SensorConfig cfg;
    IrSeeker seeker(cfg, 7);
    auto scene = make_ir_scene();
    auto m = seeker.step(scene);
    EXPECT_TRUE(m.tracking);
    EXPECT_FALSE(m.locked_on_flare);
    EXPECT_NEAR(m.bearing_rad, 0.0, 0.01);
}

TEST(IrSeeker, LocksOnBrightFlareWhenOverridesDiscriminator) {
    SensorConfig cfg;
    cfg.ir_discriminator = 2.0;
    IrSeeker seeker(cfg, 7);
    auto scene = make_ir_scene();

    FlareEvent f;
    f.t_s = -1.0;
    f.position = Vec3{4900, 10, 0};
    f.velocity = Vec3{0, 0, 0};
    f.i_peak_w_sr = 10000.0;
    f.tau_burn_s = 4.0;
    f.i_target_w_sr = 100.0;
    scene.active_flares.push_back(f);
    scene.t_s = 0.0;

    auto m = seeker.step(scene);
    EXPECT_TRUE(m.tracking);
    EXPECT_TRUE(m.locked_on_flare);
}

TEST(IrSeeker, RetainsTargetWhenDiscriminatorHoldsIt) {
    SensorConfig cfg;
    cfg.ir_discriminator = 0.01; // very lenient retention
    IrSeeker seeker(cfg, 7);
    auto scene = make_ir_scene();

    FlareEvent f;
    f.t_s = -1.0;
    f.position = Vec3{4900, 10, 0};
    f.velocity = Vec3{0, 0, 0};
    f.i_peak_w_sr = 500.0;
    f.tau_burn_s = 4.0;
    f.i_target_w_sr = 50000.0; // target dominates
    scene.active_flares.push_back(f);

    auto m = seeker.step(scene);
    EXPECT_TRUE(m.tracking);
    EXPECT_FALSE(m.locked_on_flare);
}

TEST(IrSeeker, OutOfFovNoTrack) {
    SensorConfig cfg;
    cfg.ir_fov_rad = 0.01;
    IrSeeker seeker(cfg, 7);
    auto scene = make_ir_scene();
    scene.targets.front().position = Vec3{0, 5000, 0};
    auto m = seeker.step(scene);
    EXPECT_FALSE(m.tracking);
}

TEST(IrSeeker, DeterministicWithSameSeed) {
    SensorConfig cfg;
    IrSeeker a(cfg, 99);
    IrSeeker b(cfg, 99);
    auto sa = make_ir_scene();
    auto sb = make_ir_scene();
    for (int i = 0; i < 10; ++i) {
        sa.t_s = sb.t_s = 0.1 * i;
        auto ma = a.step(sa);
        auto mb = b.step(sb);
        EXPECT_EQ(ma.tracking, mb.tracking);
        if (ma.tracking) {
            EXPECT_DOUBLE_EQ(ma.bearing_rad, mb.bearing_rad);
        }
    }
}
