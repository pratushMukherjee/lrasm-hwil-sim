#pragma once

#include "lrasm/util/vec3.hpp"

namespace lrasm {

// 6-DOF state in NED frame (North-East-Down). Angular velocity is body frame.
struct RigidBodyState {
    Vec3 position;         // m
    Vec3 velocity;         // m/s
    Quat orientation;      // body->world
    Vec3 angular_velocity; // rad/s (body)
};

// Simple constant-accel Euler integration step. Wind, drag, etc. are out of
// scope — this is HWIL sensor/countermeasure sim, not a 6-DOF aero model.
// Accel is expressed in world (NED) frame.
void integrate_rigid_body(RigidBodyState& s, const Vec3& accel_world, double dt);

// Horizontal distance between two NED positions.
double planar_distance(const Vec3& a, const Vec3& b);

// 3D distance.
double distance_3d(const Vec3& a, const Vec3& b);

} // namespace lrasm
