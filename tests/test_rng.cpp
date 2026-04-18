#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "lrasm/util/rng.hpp"

using namespace lrasm;

TEST(Rng, DeterministicSequence) {
    Rng a(12345);
    Rng b(12345);
    for (int i = 0; i < 100; ++i) {
        EXPECT_EQ(a.next_u64(), b.next_u64());
    }
}

TEST(Rng, ReseedResets) {
    Rng a(12345);
    auto v1 = a.next_u64();
    a.reseed(12345);
    auto v2 = a.next_u64();
    EXPECT_EQ(v1, v2);
}

TEST(Rng, UniformInRange) {
    Rng r(42);
    for (int i = 0; i < 10000; ++i) {
        const double u = r.uniform();
        EXPECT_GE(u, 0.0);
        EXPECT_LT(u, 1.0);
    }
}

TEST(Rng, NormalApproximatelyZeroMean) {
    Rng r(42);
    double sum = 0.0;
    double sq = 0.0;
    const int n = 50000;
    for (int i = 0; i < n; ++i) {
        const double x = r.normal();
        sum += x;
        sq += x * x;
    }
    const double mean = sum / n;
    const double var = sq / n - mean * mean;
    EXPECT_NEAR(mean, 0.0, 0.05);
    EXPECT_NEAR(var, 1.0, 0.05);
}

TEST(Rng, NormalScaled) {
    Rng r(42);
    double sq = 0.0;
    const int n = 50000;
    for (int i = 0; i < n; ++i) {
        const double x = r.normal(2.0);
        sq += x * x;
    }
    EXPECT_NEAR(sq / n, 4.0, 0.2);
}

TEST(Rng, DifferentSeedsDifferentStreams) {
    Rng a(1);
    Rng b(2);
    bool any_different = false;
    for (int i = 0; i < 10; ++i) {
        if (a.next_u64() != b.next_u64()) any_different = true;
    }
    EXPECT_TRUE(any_different);
}
