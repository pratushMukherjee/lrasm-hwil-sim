// Headless LRASM sim: loads scenario JSON, runs deterministic fast-sim,
// writes binary telemetry.
//
// Usage:
//   lrasm_sim <scenario.json> [--log <path>] [--duration <seconds>] [--realtime]

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "lrasm/clock.hpp"
#include "lrasm/sim_driver.hpp"
#include "lrasm/truth/scenario.hpp"
#include "lrasm/util/logger.hpp"

namespace {

void print_usage() {
    std::cerr << "Usage: lrasm_sim <scenario.json> [--log <path>]"
              << " [--duration <seconds>] [--realtime]\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage();
        return 2;
    }

    std::string scenario_path = argv[1];
    std::string log_path;
    double override_duration = -1.0;
    bool realtime = false;

    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--log" && i + 1 < argc) {
            log_path = argv[++i];
        } else if (a == "--duration" && i + 1 < argc) {
            override_duration = std::atof(argv[++i]);
        } else if (a == "--realtime") {
            realtime = true;
        } else {
            std::cerr << "unknown argument: " << a << "\n";
            print_usage();
            return 2;
        }
    }

    lrasm::Scenario sc;
    try {
        sc = lrasm::load_scenario(scenario_path);
    } catch (const std::exception& e) {
        std::cerr << "failed to load scenario: " << e.what() << "\n";
        return 1;
    }

    if (override_duration > 0.0) sc.duration_s = override_duration;

    lrasm::BinaryLogger logger;
    if (!log_path.empty()) {
        if (!logger.open(log_path)) {
            std::cerr << "failed to open log file: " << log_path << "\n";
            return 1;
        }
    }

    std::unique_ptr<lrasm::IClock> clock;
    if (realtime) {
        clock = std::make_unique<lrasm::SteadyClock>();
    } else {
        clock = std::make_unique<lrasm::FakeClock>();
    }

    auto res = lrasm::run_scenario(sc, *clock, log_path.empty() ? nullptr : &logger);

    std::cout << "scenario=" << sc.name
              << " steps=" << res.steps
              << " duration_s=" << res.duration_s
              << " closest_approach_m=" << res.closest_approach_m
              << "\n";

    if (sc.expected_miss_m && sc.miss_tolerance_m) {
        const double lo = *sc.expected_miss_m - *sc.miss_tolerance_m;
        const double hi = *sc.expected_miss_m + *sc.miss_tolerance_m;
        if (res.closest_approach_m < lo || res.closest_approach_m > hi) {
            std::cerr << "miss-distance outside tolerance: got "
                      << res.closest_approach_m << " expected ["
                      << lo << ", " << hi << "]\n";
            return 3;
        }
    }

    return 0;
}
