// Replay: reads a binary telemetry file and emits CSV to stdout.
//
// Usage: replay <telemetry.bin>

#include <cstdio>
#include <iostream>
#include <string>

#include "lrasm/util/logger.hpp"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: replay <telemetry.bin>\n";
        return 2;
    }

    lrasm::BinaryReader reader;
    if (!reader.open(argv[1])) {
        std::cerr << "failed to open: " << argv[1] << "\n";
        return 1;
    }

    std::cout << lrasm::csv_header() << "\n";
    lrasm::TelemetryRecord rec{};
    std::size_t n = 0;
    while (reader.next(rec)) {
        std::cout << lrasm::csv_row(rec) << "\n";
        ++n;
    }
    std::cerr << "read " << n << " records\n";
    return 0;
}
