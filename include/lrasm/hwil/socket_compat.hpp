#pragma once

// Unified socket API. On Windows uses Winsock2; on POSIX uses BSD sockets.
// NetInit is a RAII helper for WSAStartup/WSACleanup.

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using socket_t = SOCKET;
using socklen_t_compat = int;
static constexpr socket_t kInvalidSocket = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
using socket_t = int;
using socklen_t_compat = socklen_t;
static constexpr socket_t kInvalidSocket = -1;
#endif

#include <cstdint>
#include <stdexcept>
#include <string>

namespace lrasm::net {

inline void close_socket(socket_t s) {
    if (s == kInvalidSocket) return;
#ifdef _WIN32
    closesocket(s);
#else
    ::close(s);
#endif
}

inline int last_error() {
#ifdef _WIN32
    return WSAGetLastError();
#else
    return errno;
#endif
}

// RAII wrapper around WSAStartup / WSACleanup (no-op on POSIX).
class NetInit {
  public:
    NetInit() {
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            throw std::runtime_error("WSAStartup failed");
        }
        inited_ = true;
#endif
    }

    ~NetInit() {
#ifdef _WIN32
        if (inited_) WSACleanup();
#endif
    }

    NetInit(const NetInit&) = delete;
    NetInit& operator=(const NetInit&) = delete;

  private:
#ifdef _WIN32
    bool inited_{false};
#endif
};

} // namespace lrasm::net
