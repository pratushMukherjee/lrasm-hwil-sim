#pragma once

#include "lrasm/truth/rigid_body.hpp"
#include "lrasm/truth/scenario.hpp"

namespace lrasm {

// Aggregate truth scene passed to sensors each tick. Built by the sim driver
// from the scenario plus current missile state.
struct TruthScene {
    double t_s{0.0};
    RigidBodyState missile;
    std::vector<TargetShip> targets;
    std::vector<ChaffEvent> active_chaff;
    std::vector<FlareEvent> active_flares;
    std::vector<JammerEvent> active_jammers;
    bool gps_denied{false};
};

} // namespace lrasm
