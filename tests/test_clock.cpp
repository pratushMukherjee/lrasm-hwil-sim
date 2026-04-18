#include <gtest/gtest.h>

#include "lrasm/clock.hpp"

using namespace lrasm;

TEST(FakeClock, StartsAtZeroByDefault) {
    FakeClock c;
    EXPECT_EQ(c.now_ns(), 0);
}

TEST(FakeClock, AdvanceByNs) {
    FakeClock c;
    c.advance_ns(1'000'000);
    EXPECT_EQ(c.now_ns(), 1'000'000);
}

TEST(FakeClock, AdvanceByMs) {
    FakeClock c;
    c.advance_ms(10.0);
    EXPECT_EQ(c.now_ns(), 10'000'000);
}

TEST(FakeClock, SleepUntilMovesForward) {
    FakeClock c;
    c.sleep_until_ns(500'000);
    EXPECT_EQ(c.now_ns(), 500'000);
}

TEST(FakeClock, SleepUntilPastIsNoop) {
    FakeClock c;
    c.advance_ns(1000);
    c.sleep_until_ns(500);
    EXPECT_EQ(c.now_ns(), 1000);
}

TEST(SteadyClock, MonotonicallyIncreases) {
    SteadyClock c;
    auto t1 = c.now_ns();
    auto t2 = c.now_ns();
    EXPECT_GE(t2, t1);
}
