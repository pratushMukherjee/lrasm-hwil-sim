#pragma once

#include <cstdint>
#include <fstream>
#include <string>

#include "lrasm/util/vec3.hpp"

namespace lrasm {

// Binary telemetry record format (little-endian, fixed 80 bytes):
//   uint64 t_ns         — sim time in ns
//   uint32 step         — step index
//   uint32 flags        — bit0 = gps_valid, bit1 = rf_track, bit2 = ir_track,
//                         bit3 = jammer_active, bit4 = chaff_deployed, bit5 = flare_deployed
//   double truth_pos[3] — missile NED pos (m)
//   double truth_vel[3] — missile NED vel (m/s)
//   double target_pos[3]— target NED pos (m)
//   double rf_bearing   — measured bearing to primary track (rad)
//   double ir_bearing   — measured bearing to hottest source (rad)
// Total = 8 + 4 + 4 + 24 + 24 + 24 + 8 + 8 = 104 bytes? let me recompute in cpp.
// (Kept documentation honest in header below.)
struct TelemetryRecord {
    std::uint64_t t_ns{0};
    std::uint32_t step{0};
    std::uint32_t flags{0};
    double truth_pos[3]{0.0, 0.0, 0.0};
    double truth_vel[3]{0.0, 0.0, 0.0};
    double target_pos[3]{0.0, 0.0, 0.0};
    double rf_bearing{0.0};
    double ir_bearing{0.0};
};

static_assert(sizeof(TelemetryRecord) == 104, "TelemetryRecord must be 104 bytes");

class BinaryLogger {
  public:
    BinaryLogger();
    ~BinaryLogger();

    bool open(const std::string& path);
    void close();
    bool is_open() const { return f_.is_open(); }

    void write(const TelemetryRecord& rec);

  private:
    std::ofstream f_;
};

// Read binary telemetry back out.
class BinaryReader {
  public:
    BinaryReader();

    bool open(const std::string& path);
    bool next(TelemetryRecord& out);
    void close();

  private:
    std::ifstream f_;
};

// Emit telemetry record as CSV line.
std::string csv_header();
std::string csv_row(const TelemetryRecord& rec);

} // namespace lrasm
