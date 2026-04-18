#include "lrasm/util/rng.hpp"

#include <cmath>

#include "lrasm/util/vec3.hpp"

namespace lrasm {


Rng::Rng(std::uint64_t seed) {
    reseed(seed);
}

void Rng::reseed(std::uint64_t seed) {
    // Avoid the all-zero absorbing state.
    state_ = (seed == 0ULL) ? 0xDEADBEEFCAFEBABEULL : seed;
    has_spare_ = false;
    spare_ = 0.0;
}

std::uint64_t Rng::next_u64() {
    // xorshift64* variant for good statistical properties.
    std::uint64_t x = state_;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    state_ = x;
    return x * 0x2545F4914F6CDD1DULL;
}

double Rng::uniform() {
    // Use top 53 bits for double precision.
    const std::uint64_t v = next_u64() >> 11;
    return static_cast<double>(v) * (1.0 / 9007199254740992.0);
}

double Rng::normal() {
    if (has_spare_) {
        has_spare_ = false;
        return spare_;
    }
    // Box-Muller: reject u close to 0 to avoid log(0).
    double u1;
    do {
        u1 = uniform();
    } while (u1 < 1e-300);
    const double u2 = uniform();
    const double r = std::sqrt(-2.0 * std::log(u1));
    const double theta = kTwoPi * u2;
    spare_ = r * std::sin(theta);
    has_spare_ = true;
    return r * std::cos(theta);
}

double Rng::normal(double sigma) {
    return sigma * normal();
}

} // namespace lrasm
