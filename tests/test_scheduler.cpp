#include <gtest/gtest.h>

#include <atomic>

#include "lrasm/clock.hpp"
#include "lrasm/scheduler.hpp"

using namespace lrasm;

TEST(Scheduler, RunsExactNumberOfStepsFor1Sec) {
    FakeClock c;
    Scheduler s(c, 100.0);
    int count = 0;
    s.add("tick", [&](double, NanosecondsRep) {
        ++count;
        return true;
    });
    s.run_until(1'000'000'000); // 1 second in ns
    EXPECT_EQ(count, 100);
}

TEST(Scheduler, TasksRunInOrder) {
    FakeClock c;
    Scheduler s(c, 100.0);
    std::vector<int> order;
    s.add("a", [&](double, NanosecondsRep) { order.push_back(1); return true; });
    s.add("b", [&](double, NanosecondsRep) { order.push_back(2); return true; });
    s.add("c", [&](double, NanosecondsRep) { order.push_back(3); return true; });
    s.run_until(50'000'000); // 5 steps
    ASSERT_GE(order.size(), 15u);
    EXPECT_EQ(order[0], 1);
    EXPECT_EQ(order[1], 2);
    EXPECT_EQ(order[2], 3);
    EXPECT_EQ(order[3], 1);
}

TEST(Scheduler, ReturningFalseHalts) {
    FakeClock c;
    Scheduler s(c, 100.0);
    int count = 0;
    s.add("halt", [&](double, NanosecondsRep) {
        ++count;
        return count < 5;
    });
    s.run_until(1'000'000'000);
    EXPECT_EQ(count, 5);
}

TEST(Scheduler, DtIs10msAt100Hz) {
    FakeClock c;
    Scheduler s(c, 100.0);
    EXPECT_NEAR(s.dt(), 0.01, 1e-12);
}

TEST(Scheduler, StepCountReflectsExecutedTicks) {
    FakeClock c;
    Scheduler s(c, 1000.0); // 1 kHz
    s.add("n", [](double, NanosecondsRep) { return true; });
    s.run_until(5'000'000); // 5 ms = 5 steps
    EXPECT_EQ(s.step_count(), 5u);
}
