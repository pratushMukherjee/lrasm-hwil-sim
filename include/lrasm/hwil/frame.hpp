#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace lrasm::hwil {

// Frame layout on wire (little-endian):
//   uint32 magic = 0xA55A5AA5
//   uint16 msg_id
//   uint32 len
//   uint8  payload[len]
//   uint16 crc16  (CRC-16-CCITT over magic..payload[len-1] inclusive)
constexpr std::uint32_t kMagic = 0xA55A5AA5u;
constexpr std::size_t kHeaderSize = 4 + 2 + 4; // magic + msg_id + len
constexpr std::size_t kTrailerSize = 2;        // crc16
constexpr std::size_t kFrameOverhead = kHeaderSize + kTrailerSize;

// CRC-16-CCITT (poly=0x1021, init=0xFFFF, no reflection, no xorout).
// Table-free implementation.
std::uint16_t crc16_ccitt(const std::uint8_t* data, std::size_t len,
                          std::uint16_t init = 0xFFFF);

// Encode a payload into a complete frame. Returns the full byte buffer.
std::vector<std::uint8_t> encode_frame(std::uint16_t msg_id,
                                       const std::uint8_t* payload,
                                       std::size_t payload_len);

// Decode a frame from the front of `buf`. On success returns bytes consumed
// and fills msg_id/payload; on failure returns 0. Payload is copied out.
// If buf doesn't contain a complete frame yet, returns 0 (caller should
// accumulate more data).
struct DecodedFrame {
    std::uint16_t msg_id{0};
    std::vector<std::uint8_t> payload;
};

enum class DecodeStatus {
    kOk,
    kNeedMoreData,
    kBadMagic,
    kBadCrc,
    kMalformed,
};

// Attempt to decode exactly one frame. Sets `consumed` to bytes advanced.
DecodeStatus decode_frame(const std::uint8_t* buf, std::size_t len,
                          DecodedFrame& out, std::size_t& consumed);

} // namespace lrasm::hwil
