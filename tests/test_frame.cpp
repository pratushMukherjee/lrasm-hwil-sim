#include <gtest/gtest.h>

#include <cstring>

#include "lrasm/hwil/frame.hpp"

using namespace lrasm::hwil;

TEST(Crc16Ccitt, KnownAnswer123456789) {
    const char* s = "123456789";
    const auto crc = crc16_ccitt(reinterpret_cast<const std::uint8_t*>(s), 9);
    EXPECT_EQ(crc, 0x29B1);
}

TEST(Crc16Ccitt, EmptyInput) {
    const auto crc = crc16_ccitt(nullptr, 0);
    EXPECT_EQ(crc, 0xFFFF);
}

TEST(Crc16Ccitt, SingleByteZero) {
    std::uint8_t b = 0;
    const auto crc = crc16_ccitt(&b, 1);
    EXPECT_EQ(crc, 0xE1F0);
}

TEST(Crc16Ccitt, AllZeros9Bytes) {
    std::uint8_t buf[9] = {0};
    const auto crc = crc16_ccitt(buf, 9);
    EXPECT_NE(crc, 0x0000);
}

TEST(Frame, EncodeDecodeRoundTrip) {
    const std::uint8_t payload[] = {1, 2, 3, 4, 5};
    auto buf = encode_frame(0x1234, payload, sizeof(payload));
    EXPECT_GT(buf.size(), sizeof(payload));

    DecodedFrame d;
    std::size_t consumed = 0;
    const auto status = decode_frame(buf.data(), buf.size(), d, consumed);
    EXPECT_EQ(status, DecodeStatus::kOk);
    EXPECT_EQ(consumed, buf.size());
    EXPECT_EQ(d.msg_id, 0x1234);
    ASSERT_EQ(d.payload.size(), sizeof(payload));
    EXPECT_EQ(std::memcmp(d.payload.data(), payload, sizeof(payload)), 0);
}

TEST(Frame, DecodeRejectsBadMagic) {
    const std::uint8_t payload[] = {9, 9, 9};
    auto buf = encode_frame(0x55, payload, 3);
    buf[0] = 0; // corrupt magic

    DecodedFrame d;
    std::size_t consumed = 0;
    const auto status = decode_frame(buf.data(), buf.size(), d, consumed);
    EXPECT_EQ(status, DecodeStatus::kBadMagic);
}

TEST(Frame, DecodeDetectsCorruptedCrc) {
    const std::uint8_t payload[] = {9, 9, 9};
    auto buf = encode_frame(0x55, payload, 3);
    buf.back() ^= 0x01u; // flip a bit in CRC

    DecodedFrame d;
    std::size_t consumed = 0;
    const auto status = decode_frame(buf.data(), buf.size(), d, consumed);
    EXPECT_EQ(status, DecodeStatus::kBadCrc);
}

TEST(Frame, NeedMoreDataWhenShort) {
    const std::uint8_t payload[] = {9, 9, 9};
    auto buf = encode_frame(0x55, payload, 3);
    DecodedFrame d;
    std::size_t consumed = 0;
    EXPECT_EQ(decode_frame(buf.data(), 3, d, consumed),
              DecodeStatus::kNeedMoreData);
}

TEST(Frame, EmptyPayloadRoundTrip) {
    auto buf = encode_frame(0x77, nullptr, 0);
    DecodedFrame d;
    std::size_t consumed = 0;
    const auto status = decode_frame(buf.data(), buf.size(), d, consumed);
    EXPECT_EQ(status, DecodeStatus::kOk);
    EXPECT_EQ(d.msg_id, 0x77);
    EXPECT_TRUE(d.payload.empty());
}

TEST(Frame, LargePayload) {
    std::vector<std::uint8_t> pl(1024);
    for (std::size_t i = 0; i < pl.size(); ++i) pl[i] = static_cast<std::uint8_t>(i & 0xFF);
    auto buf = encode_frame(0xABCD, pl.data(), pl.size());
    DecodedFrame d;
    std::size_t consumed = 0;
    EXPECT_EQ(decode_frame(buf.data(), buf.size(), d, consumed), DecodeStatus::kOk);
    EXPECT_EQ(d.payload.size(), 1024u);
    EXPECT_EQ(std::memcmp(d.payload.data(), pl.data(), pl.size()), 0);
}
