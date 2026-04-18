#include "lrasm/truth/rigid_body.hpp"

#include <cmath>

namespace lrasm {

void integrate_rigid_body(RigidBodyState& s, const Vec3& accel_world, double dt) {
    s.position += s.velocity * dt + accel_world * (0.5 * dt * dt);
    s.velocity += accel_world * dt;

    // Integrate orientation via small-angle quaternion update.
    const double wn = s.angular_velocity.norm();
    if (wn > 1e-12) {
        const double angle = wn * dt;
        const Vec3 axis = s.angular_velocity / wn;
        const Quat dq = Quat::from_axis_angle(axis, angle);
        s.orientation = (s.orientation * dq).normalized();
    }
}

double planar_distance(const Vec3& a, const Vec3& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

double distance_3d(const Vec3& a, const Vec3& b) {
    return (a - b).norm();
}

} // namespace lrasm
