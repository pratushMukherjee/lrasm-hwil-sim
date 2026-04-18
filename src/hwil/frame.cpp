#include "lrasm/hwil/frame.hpp"

#include <cstring>

namespace lrasm::hwil {

std::uint16_t crc16_ccitt(const std::uint8_t* data, std::size_t len, std::uint16_t init) {
    std::uint16_t crc = init;
    for (std::size_t i = 0; i < len; ++i) {
        crc = static_cast<std::uint16_t>(crc ^ (static_cast<std::uint16_t>(data[i]) << 8));
        for (int b = 0; b < 8; ++b) {
            if (crc & 0x8000u) {
                crc = static_cast<std::uint16_t>((crc << 1) ^ 0x1021u);
            } else {
                crc = static_cast<std::uint16_t>(crc << 1);
            }
        }
    }
    return crc;
}

namespace {
inline void write_u16_le(std::uint8_t* p, std::uint16_t v) {
    p[0] = static_cast<std::uint8_t>(v & 0xFFu);
    p[1] = static_cast<std::uint8_t>((v >> 8) & 0xFFu);
}

inline void write_u32_le(std::uint8_t* p, std::uint32_t v) {
    p[0] = static_cast<std::uint8_t>(v & 0xFFu);
    p[1] = static_cast<std::uint8_t>((v >> 8) & 0xFFu);
    p[2] = static_cast<std::uint8_t>((v >> 16) & 0xFFu);
    p[3] = static_cast<std::uint8_t>((v >> 24) & 0xFFu);
}

inline std::uint16_t read_u16_le(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(p[0]) | (static_cast<std::uint16_t>(p[1]) << 8));
}

inline std::uint32_t read_u32_le(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}
} // namespace

std::vector<std::uint8_t> encode_frame(std::uint16_t msg_id, const std::uint8_t* payload,
                                       std::size_t payload_len) {
    std::vector<std::uint8_t> out(kFrameOverhead + payload_len);
    write_u32_le(out.data() + 0, kMagic);
    write_u16_le(out.data() + 4, msg_id);
    write_u32_le(out.data() + 6, static_cast<std::uint32_t>(payload_len));
    if (payload_len > 0 && payload != nullptr) {
        std::memcpy(out.data() + kHeaderSize, payload, payload_len);
    }
    const std::uint16_t crc = crc16_ccitt(out.data(), kHeaderSize + payload_len);
    write_u16_le(out.data() + kHeaderSize + payload_len, crc);
    return out;
}

DecodeStatus decode_frame(const std::uint8_t* buf, std::size_t len, DecodedFrame& out,
                          std::size_t& consumed) {
    consumed = 0;
    if (len < kHeaderSize) return DecodeStatus::kNeedMoreData;

    const std::uint32_t magic = read_u32_le(buf + 0);
    if (magic != kMagic) return DecodeStatus::kBadMagic;

    const std::uint16_t msg_id = read_u16_le(buf + 4);
    const std::uint32_t plen = read_u32_le(buf + 6);
    // Reject absurdly large payloads to avoid denial of service.
    if (plen > (1u << 24)) return DecodeStatus::kMalformed;

    const std::size_t total = kHeaderSize + plen + kTrailerSize;
    if (len < total) return DecodeStatus::kNeedMoreData;

    const std::uint16_t crc_expected = crc16_ccitt(buf, kHeaderSize + plen);
    const std::uint16_t crc_actual = read_u16_le(buf + kHeaderSize + plen);
    if (crc_expected != crc_actual) return DecodeStatus::kBadCrc;

    out.msg_id = msg_id;
    out.payload.assign(buf + kHeaderSize, buf + kHeaderSize + plen);
    consumed = total;
    return DecodeStatus::kOk;
}

} // namespace lrasm::hwil
