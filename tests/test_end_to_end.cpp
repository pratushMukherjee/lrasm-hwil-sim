#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "lrasm/clock.hpp"
#include "lrasm/sim_driver.hpp"
#include "lrasm/truth/scenario.hpp"
#include "lrasm/util/logger.hpp"

#ifndef LRASM_SCENARIOS_DIR
#define LRASM_SCENARIOS_DIR "scenarios"
#endif

using namespace lrasm;

static std::string path(const char* name) {
    return std::string(LRASM_SCENARIOS_DIR) + "/" + name;
}

TEST(EndToEnd, BaselineScenarioConverges) {
    auto sc = load_scenario(path("baseline_ship_transit.json"));
    FakeClock clock;
    auto res = run_scenario(sc, clock, nullptr);
    EXPECT_GT(res.steps, 100u);
    // Missile is coasting at 250 m/s; it won't actually intercept the target
    // without active guidance, but our simple PN-style steer should bring the
    // closest approach well under the 5km initial separation.
    EXPECT_LT(res.closest_approach_m, 500.0);
}

TEST(EndToEnd, ChaffDecoyDoesNotCrashSim) {
    auto sc = load_scenario(path("chaff_decoy.json"));
    sc.duration_s = 15.0;
    FakeClock clock;
    auto res = run_scenario(sc, clock, nullptr);
    EXPECT_GT(res.steps, 100u);
}

TEST(EndToEnd, FlareSalvoRuns) {
    auto sc = load_scenario(path("flare_salvo.json"));
    sc.duration_s = 10.0;
    FakeClock clock;
    auto res = run_scenario(sc, clock, nullptr);
    EXPECT_GT(res.steps, 100u);
}

TEST(EndToEnd, GpsDeniedRuns) {
    auto sc = load_scenario(path("gps_denied_ingress.json"));
    sc.duration_s = 20.0;
    FakeClock clock;
    auto res = run_scenario(sc, clock, nullptr);
    EXPECT_GT(res.steps, 100u);
}

TEST(EndToEnd, MultiThreatRuns) {
    auto sc = load_scenario(path("multi_threat.json"));
    sc.duration_s = 15.0;
    FakeClock clock;
    auto res = run_scenario(sc, clock, nullptr);
    EXPECT_GT(res.steps, 100u);
}

// Three consecutive runs of baseline must produce byte-identical telemetry.
TEST(EndToEnd, ByteIdenticalAcrossThreeRuns) {
    auto sc = load_scenario(path("baseline_ship_transit.json"));
    sc.duration_s = 5.0;

    std::vector<std::string> paths = {
        "end_to_end_run1.bin", "end_to_end_run2.bin", "end_to_end_run3.bin"};

    for (const auto& p : paths) {
        FakeClock clock;
        BinaryLogger logger;
        ASSERT_TRUE(logger.open(p));
        (void)run_scenario(sc, clock, &logger);
        logger.close();
    }

    auto read_all = [](const std::string& p) {
        std::ifstream ifs(p, std::ios::binary);
        return std::vector<char>((std::istreambuf_iterator<char>(ifs)),
                                 std::istreambuf_iterator<char>());
    };

    auto a = read_all(paths[0]);
    auto b = read_all(paths[1]);
    auto c = read_all(paths[2]);
    ASSERT_EQ(a.size(), b.size());
    ASSERT_EQ(b.size(), c.size());
    EXPECT_EQ(a, b);
    EXPECT_EQ(b, c);

    for (const auto& p : paths) std::remove(p.c_str());
}
