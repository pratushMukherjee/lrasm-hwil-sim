#include <gtest/gtest.h>

#include <string>

#include "lrasm/truth/scenario.hpp"

#ifndef LRASM_SCENARIOS_DIR
#define LRASM_SCENARIOS_DIR "scenarios"
#endif

using namespace lrasm;

static std::string path(const char* name) {
    return std::string(LRASM_SCENARIOS_DIR) + "/" + name;
}

TEST(ScenarioLoader, LoadsBaseline) {
    auto s = load_scenario(path("baseline_ship_transit.json"));
    EXPECT_EQ(s.name, "baseline_ship_transit");
    EXPECT_EQ(s.seed, 42u);
    EXPECT_NEAR(s.duration_s, 60.0, 1e-9);
    ASSERT_EQ(s.targets.size(), 1u);
    EXPECT_EQ(s.targets[0].class_name, "destroyer");
}

TEST(ScenarioLoader, LoadsChaff) {
    auto s = load_scenario(path("chaff_decoy.json"));
    EXPECT_EQ(s.name, "chaff_decoy");
    EXPECT_GE(s.chaff.size(), 1u);
    EXPECT_GT(s.chaff[0].sigma0_m2, 0.0);
}

TEST(ScenarioLoader, LoadsFlare) {
    auto s = load_scenario(path("flare_salvo.json"));
    EXPECT_EQ(s.name, "flare_salvo");
    EXPECT_GE(s.flares.size(), 3u);
}

TEST(ScenarioLoader, LoadsGpsDenied) {
    auto s = load_scenario(path("gps_denied_ingress.json"));
    EXPECT_EQ(s.name, "gps_denied_ingress");
    EXPECT_GE(s.gps_denial.size(), 1u);
    EXPECT_GT(s.gps_denial[0].t_s_off, s.gps_denial[0].t_s_on);
}

TEST(ScenarioLoader, LoadsMultiThreat) {
    auto s = load_scenario(path("multi_threat.json"));
    EXPECT_EQ(s.name, "multi_threat");
    EXPECT_GE(s.jammers.size(), 1u);
    EXPECT_GE(s.chaff.size(), 1u);
    EXPECT_GE(s.flares.size(), 1u);
}

TEST(ScenarioLoader, BadPathThrows) {
    EXPECT_THROW(load_scenario("does_not_exist.json"), std::runtime_error);
}
