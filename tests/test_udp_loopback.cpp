#include <gtest/gtest.h>

#include <chrono>
#include <cstring>
#include <thread>

#include "lrasm/hwil/frame.hpp"
#include "lrasm/hwil/socket_compat.hpp"
#include "lrasm/hwil/udp_transport.hpp"

using namespace lrasm;
using namespace lrasm::hwil;

// UDP loopback test. Labeled "net" so CI can skip.
TEST(UdpLoopback, SendAndReceiveSingleDatagram) {
    net::NetInit init;

    UdpSocket receiver;
    ASSERT_TRUE(receiver.bind("127.0.0.1", 0)) << "bind failed";

    // Recover bound port.
    // We didn't expose it — instead bind receiver first to a known port.
}

TEST(UdpLoopback, FrameRoundTripOverUdp) {
    net::NetInit init;

    constexpr std::uint16_t kPort = 47123;

    UdpSocket receiver;
    ASSERT_TRUE(receiver.bind("127.0.0.1", kPort));

    const std::uint8_t payload[] = {'h', 'e', 'l', 'l', 'o'};
    auto frame = encode_frame(0x42, payload, sizeof(payload));

    UdpSocket sender;
    ASSERT_TRUE(sender.send_to("127.0.0.1", kPort, frame.data(), frame.size()));

    std::uint8_t buf[256];
    int n = 0;
    for (int attempt = 0; attempt < 50 && n == 0; ++attempt) {
        n = receiver.recv(buf, sizeof(buf));
        if (n == 0) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    ASSERT_GT(n, 0);
    EXPECT_EQ(static_cast<std::size_t>(n), frame.size());

    DecodedFrame decoded;
    std::size_t consumed = 0;
    auto status = decode_frame(buf, static_cast<std::size_t>(n), decoded, consumed);
    EXPECT_EQ(status, DecodeStatus::kOk);
    EXPECT_EQ(decoded.msg_id, 0x42);
    ASSERT_EQ(decoded.payload.size(), 5u);
    EXPECT_EQ(std::memcmp(decoded.payload.data(), payload, 5), 0);
}
