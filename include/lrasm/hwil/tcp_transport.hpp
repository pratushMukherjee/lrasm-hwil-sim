#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "lrasm/hwil/socket_compat.hpp"

namespace lrasm::hwil {

// Blocking-accept TCP listener with non-blocking client socket. Very minimal —
// intended for the HWIL bridge app to push telemetry to an external monitor.
class TcpListener {
  public:
    TcpListener();
    ~TcpListener();

    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;

    bool listen(const std::string& host, std::uint16_t port, int backlog = 4);

    // Returns an accepted client socket or kInvalidSocket if none pending.
    socket_t accept_nonblocking();

    void close();
    bool is_listening() const { return sock_ != kInvalidSocket; }

  private:
    socket_t sock_{kInvalidSocket};
};

class TcpClient {
  public:
    explicit TcpClient(socket_t sock = kInvalidSocket);
    ~TcpClient();

    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    TcpClient(TcpClient&& other) noexcept;
    TcpClient& operator=(TcpClient&& other) noexcept;

    bool connect(const std::string& host, std::uint16_t port);

    // Blocking send of exactly `len` bytes. Returns true if all bytes sent.
    bool send_all(const std::uint8_t* data, std::size_t len);

    // Non-blocking read into buffer. Returns bytes read (0 if idle, -1 on err).
    int recv_some(std::uint8_t* buf, std::size_t max_len);

    bool is_open() const { return sock_ != kInvalidSocket; }
    void close();
    socket_t raw() const { return sock_; }

  private:
    socket_t sock_{kInvalidSocket};
};

} // namespace lrasm::hwil
