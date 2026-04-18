#include <gtest/gtest.h>

#include "lrasm/truth/rigid_body.hpp"

using namespace lrasm;

TEST(RigidBody, ConstantVelocityIntegrates) {
    RigidBodyState s;
    s.velocity = Vec3{10, 0, 0};
    integrate_rigid_body(s, Vec3{0, 0, 0}, 1.0);
    EXPECT_NEAR(s.position.x, 10.0, 1e-12);
}

TEST(RigidBody, ConstantAccelIntegrates) {
    RigidBodyState s;
    s.velocity = Vec3{0, 0, 0};
    integrate_rigid_body(s, Vec3{2, 0, 0}, 1.0);
    // x = 0.5 * a * t^2 = 1.0
    EXPECT_NEAR(s.position.x, 1.0, 1e-12);
    EXPECT_NEAR(s.velocity.x, 2.0, 1e-12);
}

TEST(RigidBody, DistanceHelpers) {
    Vec3 a{0, 0, 0};
    Vec3 b{3, 4, 12};
    EXPECT_NEAR(planar_distance(a, b), 5.0, 1e-12);
    EXPECT_NEAR(distance_3d(a, b), 13.0, 1e-12);
}

TEST(RigidBody, OrientationUpdate) {
    RigidBodyState s;
    s.angular_velocity = Vec3{0, 0, 1.5708}; // 90 deg/s yaw
    integrate_rigid_body(s, Vec3{0, 0, 0}, 1.0);
    // After 1 s should have rotated ~90 deg.
    Vec3 v = s.orientation.rotate({1, 0, 0});
    EXPECT_NEAR(v.y, 1.0, 0.05);
}
