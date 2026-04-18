// HWIL bridge: runs a scenario and emits framed telemetry packets over UDP
// (default) or TCP to an external HWIL consumer. Each packet carries one
// TelemetryRecord with CRC-16-CCITT integrity.
//
// Usage:
//   hwil_bridge <scenario.json> [--host <ip>] [--port <p>] [--tcp]
//               [--duration <s>]

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "lrasm/clock.hpp"
#include "lrasm/hwil/frame.hpp"
#include "lrasm/hwil/socket_compat.hpp"
#include "lrasm/hwil/tcp_transport.hpp"
#include "lrasm/hwil/udp_transport.hpp"
#include "lrasm/sim_driver.hpp"
#include "lrasm/truth/scenario.hpp"
#include "lrasm/util/logger.hpp"

namespace {

void print_usage() {
    std::cerr << "Usage: hwil_bridge <scenario.json> [--host <ip>] [--port <p>]"
              << " [--tcp] [--duration <s>]\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage();
        return 2;
    }

    std::string scenario_path = argv[1];
    std::string host = "127.0.0.1";
    std::uint16_t port = 45678;
    bool use_tcp = false;
    double override_duration = -1.0;

    for (int i = 2; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (a == "--port" && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::atoi(argv[++i]));
        } else if (a == "--tcp") {
            use_tcp = true;
        } else if (a == "--duration" && i + 1 < argc) {
            override_duration = std::atof(argv[++i]);
        } else {
            print_usage();
            return 2;
        }
    }

    lrasm::Scenario sc;
    try {
        sc = lrasm::load_scenario(scenario_path);
    } catch (const std::exception& e) {
        std::cerr << "failed to load scenario: " << e.what() << "\n";
        return 1;
    }
    if (override_duration > 0.0) sc.duration_s = override_duration;

    lrasm::net::NetInit net_init;

    lrasm::hwil::UdpSocket udp;
    lrasm::hwil::TcpClient tcp;

    if (use_tcp) {
        if (!tcp.connect(host, port)) {
            std::cerr << "tcp connect failed to " << host << ":" << port << "\n";
            return 1;
        }
    }

    constexpr std::uint16_t kMsgIdTelemetry = 0x0001;

    auto send_fn = [&](const lrasm::TelemetryRecord& rec) {
        auto frame = lrasm::hwil::encode_frame(
            kMsgIdTelemetry,
            reinterpret_cast<const std::uint8_t*>(&rec),
            sizeof(rec));
        if (use_tcp) {
            tcp.send_all(frame.data(), frame.size());
        } else {
            udp.send_to(host, port, frame.data(), frame.size());
        }
    };

    lrasm::FakeClock clock;
    auto res = lrasm::run_scenario(sc, clock, nullptr, send_fn);

    std::cout << "bridge sent " << res.steps << " records to " << host << ":" << port
              << (use_tcp ? " (tcp)" : " (udp)") << "\n";
    return 0;
}
