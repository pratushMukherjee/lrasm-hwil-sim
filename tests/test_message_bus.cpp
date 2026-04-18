#include <gtest/gtest.h>

#include <string>
#include <thread>

#include "lrasm/message_bus.hpp"

using namespace lrasm;

TEST(MessageBus, PublishToSingleSubscriber) {
    MessageBus bus;
    int received = 0;
    bus.subscribe("topic", [&](const std::any& m) {
        received = std::any_cast<int>(m);
    });
    bus.publish("topic", std::any{42});
    EXPECT_EQ(received, 42);
}

TEST(MessageBus, MultipleSubscribers) {
    MessageBus bus;
    int a = 0, b = 0;
    bus.subscribe("t", [&](const std::any& m) { a = std::any_cast<int>(m); });
    bus.subscribe("t", [&](const std::any& m) { b = std::any_cast<int>(m); });
    bus.publish("t", std::any{7});
    EXPECT_EQ(a, 7);
    EXPECT_EQ(b, 7);
}

TEST(MessageBus, Unsubscribe) {
    MessageBus bus;
    int a = 0;
    auto tok = bus.subscribe("t", [&](const std::any& m) { a = std::any_cast<int>(m); });
    bus.unsubscribe(tok);
    bus.publish("t", std::any{99});
    EXPECT_EQ(a, 0);
}

TEST(MessageBus, ChannelIsolation) {
    MessageBus bus;
    int a = 0;
    bus.subscribe("chan1", [&](const std::any& m) { a = std::any_cast<int>(m); });
    bus.publish("chan2", std::any{5});
    EXPECT_EQ(a, 0);
}

TEST(MessageBus, SubscriberCount) {
    MessageBus bus;
    EXPECT_EQ(bus.subscriber_count("x"), 0u);
    bus.subscribe("x", [](const std::any&) {});
    bus.subscribe("x", [](const std::any&) {});
    EXPECT_EQ(bus.subscriber_count("x"), 2u);
}

TEST(MessageBus, ThreadSafePublishFromMultipleThreads) {
    MessageBus bus;
    std::atomic<int> counter{0};
    bus.subscribe("n", [&](const std::any&) { counter++; });
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back([&]() {
            for (int j = 0; j < 100; ++j) bus.publish("n", std::any{1});
        });
    }
    for (auto& t : threads) t.join();
    EXPECT_EQ(counter.load(), 400);
}
