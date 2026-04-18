#include "lrasm/hwil/tcp_transport.hpp"

#include <cstring>

namespace lrasm::hwil {

static bool set_nonblocking(socket_t s) {
#ifdef _WIN32
    u_long nb = 1;
    return ioctlsocket(s, static_cast<long>(FIONBIO), &nb) == 0;
#else
    int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0) return false;
    return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

TcpListener::TcpListener() = default;

TcpListener::~TcpListener() {
    close();
}

void TcpListener::close() {
    if (sock_ != kInvalidSocket) {
        lrasm::net::close_socket(sock_);
        sock_ = kInvalidSocket;
    }
}

bool TcpListener::listen(const std::string& host, std::uint16_t port, int backlog) {
    close();
    sock_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sock_ == kInvalidSocket) return false;

    int yes = 1;
    ::setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char*>(&yes), sizeof(yes));

    if (!set_nonblocking(sock_)) {
        close();
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (host.empty() || host == "0.0.0.0") {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
    } else {
        if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
            close();
            return false;
        }
    }

    if (::bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        close();
        return false;
    }
    if (::listen(sock_, backlog) != 0) {
        close();
        return false;
    }
    return true;
}

socket_t TcpListener::accept_nonblocking() {
    if (sock_ == kInvalidSocket) return kInvalidSocket;
    sockaddr_in from{};
    socklen_t_compat fromlen = static_cast<socklen_t_compat>(sizeof(from));
    socket_t c = ::accept(sock_, reinterpret_cast<sockaddr*>(&from), &fromlen);
    if (c == kInvalidSocket) return kInvalidSocket;
    set_nonblocking(c);
    return c;
}

TcpClient::TcpClient(socket_t sock) : sock_(sock) {}

TcpClient::~TcpClient() {
    close();
}

TcpClient::TcpClient(TcpClient&& other) noexcept : sock_(other.sock_) {
    other.sock_ = kInvalidSocket;
}

TcpClient& TcpClient::operator=(TcpClient&& other) noexcept {
    if (this != &other) {
        close();
        sock_ = other.sock_;
        other.sock_ = kInvalidSocket;
    }
    return *this;
}

void TcpClient::close() {
    if (sock_ != kInvalidSocket) {
        lrasm::net::close_socket(sock_);
        sock_ = kInvalidSocket;
    }
}

bool TcpClient::connect(const std::string& host, std::uint16_t port) {
    close();
    sock_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sock_ == kInvalidSocket) return false;

    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(port);
    if (inet_pton(AF_INET, host.c_str(), &dst.sin_addr) != 1) {
        close();
        return false;
    }
    if (::connect(sock_, reinterpret_cast<sockaddr*>(&dst), sizeof(dst)) != 0) {
        close();
        return false;
    }
    set_nonblocking(sock_);
    return true;
}

bool TcpClient::send_all(const std::uint8_t* data, std::size_t len) {
    std::size_t off = 0;
    while (off < len) {
        const int n = ::send(sock_, reinterpret_cast<const char*>(data + off),
                             static_cast<int>(len - off), 0);
        if (n <= 0) return false;
        off += static_cast<std::size_t>(n);
    }
    return true;
}

int TcpClient::recv_some(std::uint8_t* buf, std::size_t max_len) {
    if (sock_ == kInvalidSocket) return -1;
    const int n = ::recv(sock_, reinterpret_cast<char*>(buf),
                         static_cast<int>(max_len), 0);
    if (n > 0) return n;
    if (n == 0) return -1; // peer closed
    return 0;              // would block or transient error
}

} // namespace lrasm::hwil
