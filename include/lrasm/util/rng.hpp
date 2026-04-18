#pragma once

#include <cstdint>

namespace lrasm {

// Deterministic xorshift64 PRNG. Every subsystem seeds its own instance with
// scenario.seed + subsystem_id, guaranteeing byte-identical telemetry across
// runs with identical scenario input.
class Rng {
  public:
    explicit Rng(std::uint64_t seed = 0xA5A5A5A5A5A5A5A5ULL);

    std::uint64_t next_u64();

    // Uniform double in [0.0, 1.0).
    double uniform();

    // Standard normal N(0, 1) using Box-Muller.
    double normal();

    // Normal with specified stdev.
    double normal(double sigma);

    void reseed(std::uint64_t seed);

  private:
    std::uint64_t state_;
    bool has_spare_{false};
    double spare_{0.0};
};

} // namespace lrasm
