#include <gtest/gtest.h>

#include <string>

#include "lrasm/clock.hpp"
#include "lrasm/sim_driver.hpp"
#include "lrasm/truth/scenario.hpp"

#ifndef LRASM_SCENARIOS_DIR
#define LRASM_SCENARIOS_DIR "scenarios"
#endif

using namespace lrasm;

static std::string path(const char* name) {
    return std::string(LRASM_SCENARIOS_DIR) + "/" + name;
}

TEST(SimDriver, StepsMatchDuration) {
    auto sc = load_scenario(path("baseline_ship_transit.json"));
    sc.duration_s = 1.0;
    sc.dt_s = 0.01;
    FakeClock clock;
    auto res = run_scenario(sc, clock, nullptr);
    EXPECT_EQ(res.steps, 100u);
}

TEST(SimDriver, PerStepCallbackCalled) {
    auto sc = load_scenario(path("baseline_ship_transit.json"));
    sc.duration_s = 0.5;
    int n = 0;
    FakeClock clock;
    run_scenario(sc, clock, nullptr, [&](const TelemetryRecord&) { ++n; });
    EXPECT_EQ(n, 50);
}
