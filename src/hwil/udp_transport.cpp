#include "lrasm/hwil/udp_transport.hpp"

#include <cstring>

namespace lrasm::hwil {

UdpSocket::UdpSocket() = default;

UdpSocket::~UdpSocket() {
    close();
}

void UdpSocket::close() {
    if (sock_ != kInvalidSocket) {
        lrasm::net::close_socket(sock_);
        sock_ = kInvalidSocket;
    }
}

bool UdpSocket::bind(const std::string& host, std::uint16_t port) {
    close();
    sock_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_ == kInvalidSocket) return false;

    // Set non-blocking.
#ifdef _WIN32
    u_long nb = 1;
    if (ioctlsocket(sock_, static_cast<long>(FIONBIO), &nb) != 0) {
        close();
        return false;
    }
#else
    int flags = fcntl(sock_, F_GETFL, 0);
    if (flags < 0 || fcntl(sock_, F_SETFL, flags | O_NONBLOCK) < 0) {
        close();
        return false;
    }
#endif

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
    return true;
}

bool UdpSocket::send_to(const std::string& host, std::uint16_t port,
                        const std::uint8_t* data, std::size_t len) {
    if (sock_ == kInvalidSocket) {
        // Create ephemeral sender.
        sock_ = ::socket(AF_INET, SOCK_DGRAM, 0);
        if (sock_ == kInvalidSocket) return false;
#ifdef _WIN32
        u_long nb = 1;
        ioctlsocket(sock_, static_cast<long>(FIONBIO), &nb);
#endif
    }
    sockaddr_in dst{};
    dst.sin_family = AF_INET;
    dst.sin_port = htons(port);
    if (inet_pton(AF_INET, host.c_str(), &dst.sin_addr) != 1) return false;

    const int n = ::sendto(sock_, reinterpret_cast<const char*>(data),
                           static_cast<int>(len), 0,
                           reinterpret_cast<sockaddr*>(&dst), sizeof(dst));
    return n == static_cast<int>(len);
}

int UdpSocket::recv(std::uint8_t* buf, std::size_t max_len, std::string* peer_host,
                    std::uint16_t* peer_port) {
    if (sock_ == kInvalidSocket) return 0;

    sockaddr_in from{};
    socklen_t_compat fromlen = static_cast<socklen_t_compat>(sizeof(from));
    const int n = ::recvfrom(sock_, reinterpret_cast<char*>(buf),
                             static_cast<int>(max_len), 0,
                             reinterpret_cast<sockaddr*>(&from), &fromlen);
    if (n <= 0) return 0;

    if (peer_host != nullptr) {
        char ipbuf[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &from.sin_addr, ipbuf, INET_ADDRSTRLEN);
        peer_host->assign(ipbuf);
    }
    if (peer_port != nullptr) {
        *peer_port = ntohs(from.sin_port);
    }
    return n;
}

} // namespace lrasm::hwil
