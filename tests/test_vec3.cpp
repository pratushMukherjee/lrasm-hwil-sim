#include <gtest/gtest.h>

#include "lrasm/util/vec3.hpp"

using namespace lrasm;

TEST(Vec3, BasicArithmetic) {
    Vec3 a{1, 2, 3};
    Vec3 b{4, 5, 6};
    auto c = a + b;
    EXPECT_DOUBLE_EQ(c.x, 5);
    EXPECT_DOUBLE_EQ(c.y, 7);
    EXPECT_DOUBLE_EQ(c.z, 9);

    auto d = b - a;
    EXPECT_DOUBLE_EQ(d.x, 3);
    EXPECT_DOUBLE_EQ(d.y, 3);
    EXPECT_DOUBLE_EQ(d.z, 3);

    auto e = a * 2.0;
    EXPECT_DOUBLE_EQ(e.x, 2);
    EXPECT_DOUBLE_EQ(e.y, 4);
    EXPECT_DOUBLE_EQ(e.z, 6);
}

TEST(Vec3, DotAndCross) {
    Vec3 a{1, 0, 0};
    Vec3 b{0, 1, 0};
    EXPECT_DOUBLE_EQ(a.dot(b), 0.0);
    Vec3 c = a.cross(b);
    EXPECT_DOUBLE_EQ(c.x, 0.0);
    EXPECT_DOUBLE_EQ(c.y, 0.0);
    EXPECT_DOUBLE_EQ(c.z, 1.0);
}

TEST(Vec3, NormAndNormalize) {
    Vec3 a{3, 4, 0};
    EXPECT_DOUBLE_EQ(a.norm(), 5.0);
    Vec3 n = a.normalized();
    EXPECT_NEAR(n.norm(), 1.0, 1e-12);
}

TEST(Vec3, NormalizeZero) {
    Vec3 z{};
    Vec3 n = z.normalized();
    EXPECT_DOUBLE_EQ(n.x, 0.0);
    EXPECT_DOUBLE_EQ(n.y, 0.0);
    EXPECT_DOUBLE_EQ(n.z, 0.0);
}

TEST(Quat, IdentityRotation) {
    Quat q{};
    Vec3 v{1, 2, 3};
    Vec3 r = q.rotate(v);
    EXPECT_NEAR(r.x, 1, 1e-12);
    EXPECT_NEAR(r.y, 2, 1e-12);
    EXPECT_NEAR(r.z, 3, 1e-12);
}

TEST(Quat, RotationAboutZ90Deg) {
    Quat q = Quat::from_axis_angle({0, 0, 1}, kPi / 2);
    Vec3 r = q.rotate({1, 0, 0});
    EXPECT_NEAR(r.x, 0.0, 1e-9);
    EXPECT_NEAR(r.y, 1.0, 1e-9);
    EXPECT_NEAR(r.z, 0.0, 1e-9);
}

TEST(Quat, Compose) {
    Quat a = Quat::from_axis_angle({0, 0, 1}, kPi / 4);
    Quat b = Quat::from_axis_angle({0, 0, 1}, kPi / 4);
    Quat c = (a * b).normalized();
    Vec3 r = c.rotate({1, 0, 0});
    EXPECT_NEAR(r.x, 0.0, 1e-9);
    EXPECT_NEAR(r.y, 1.0, 1e-9);
}
