#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "lrasm/hwil/socket_compat.hpp"

namespace lrasm::hwil {

// Minimal UDP sender/receiver. send_to() blocks briefly; recv() is non-blocking
// (returns 0 bytes if nothing available).
class UdpSocket {
  public:
    UdpSocket();
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;

    // Bind to local address. Host "" or "0.0.0.0" = INADDR_ANY.
    bool bind(const std::string& host, std::uint16_t port);

    bool send_to(const std::string& host, std::uint16_t port,
                 const std::uint8_t* data, std::size_t len);

    // Non-blocking receive. Returns bytes read (0 if no datagram pending).
    // Fills peer host/port if non-null.
    int recv(std::uint8_t* buf, std::size_t max_len,
             std::string* peer_host = nullptr,
             std::uint16_t* peer_port = nullptr);

    bool is_open() const { return sock_ != kInvalidSocket; }
    void close();

  private:
    socket_t sock_{kInvalidSocket};
};

} // namespace lrasm::hwil
