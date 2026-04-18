#include "lrasm/util/logger.hpp"

#include <cstring>
#include <sstream>

namespace lrasm {

BinaryLogger::BinaryLogger() = default;
BinaryLogger::~BinaryLogger() { close(); }

bool BinaryLogger::open(const std::string& path) {
    close();
    f_.open(path, std::ios::binary | std::ios::trunc);
    return f_.is_open();
}

void BinaryLogger::close() {
    if (f_.is_open()) f_.close();
}

void BinaryLogger::write(const TelemetryRecord& rec) {
    if (!f_.is_open()) return;
    f_.write(reinterpret_cast<const char*>(&rec), sizeof(TelemetryRecord));
}

BinaryReader::BinaryReader() = default;

bool BinaryReader::open(const std::string& path) {
    f_.open(path, std::ios::binary);
    return f_.is_open();
}

bool BinaryReader::next(TelemetryRecord& out) {
    if (!f_.is_open()) return false;
    f_.read(reinterpret_cast<char*>(&out), sizeof(TelemetryRecord));
    return static_cast<bool>(f_) && f_.gcount() == static_cast<std::streamsize>(sizeof(TelemetryRecord));
}

void BinaryReader::close() {
    if (f_.is_open()) f_.close();
}

std::string csv_header() {
    return "t_s,step,flags,"
           "truth_x,truth_y,truth_z,"
           "vx,vy,vz,"
           "tgt_x,tgt_y,tgt_z,"
           "rf_bearing_rad,ir_bearing_rad";
}

std::string csv_row(const TelemetryRecord& rec) {
    std::ostringstream os;
    os.precision(9);
    os << static_cast<double>(rec.t_ns) * 1.0e-9 << ',' << rec.step << ',' << rec.flags << ','
       << rec.truth_pos[0] << ',' << rec.truth_pos[1] << ',' << rec.truth_pos[2] << ','
       << rec.truth_vel[0] << ',' << rec.truth_vel[1] << ',' << rec.truth_vel[2] << ','
       << rec.target_pos[0] << ',' << rec.target_pos[1] << ',' << rec.target_pos[2] << ','
       << rec.rf_bearing << ',' << rec.ir_bearing;
    return os.str();
}

} // namespace lrasm
