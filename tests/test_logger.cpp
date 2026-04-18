#include <gtest/gtest.h>

#include <cstdio>
#include <string>

#include "lrasm/util/logger.hpp"

using namespace lrasm;

TEST(Logger, RoundTripBinaryRecord) {
    const std::string p = "test_logger_roundtrip.bin";

    TelemetryRecord w{};
    w.t_ns = 1234567;
    w.step = 42;
    w.flags = 0x1F;
    w.truth_pos[0] = 1.5;
    w.truth_pos[1] = -2.5;
    w.truth_pos[2] = 3.5;
    w.rf_bearing = 0.125;
    w.ir_bearing = -0.25;

    {
        BinaryLogger logger;
        ASSERT_TRUE(logger.open(p));
        logger.write(w);
        logger.write(w);
    }

    BinaryReader r;
    ASSERT_TRUE(r.open(p));
    TelemetryRecord a{};
    EXPECT_TRUE(r.next(a));
    EXPECT_EQ(a.t_ns, w.t_ns);
    EXPECT_EQ(a.step, w.step);
    EXPECT_EQ(a.flags, w.flags);
    EXPECT_DOUBLE_EQ(a.truth_pos[0], w.truth_pos[0]);
    EXPECT_DOUBLE_EQ(a.rf_bearing, w.rf_bearing);

    TelemetryRecord b{};
    EXPECT_TRUE(r.next(b));
    EXPECT_EQ(b.step, w.step);
    TelemetryRecord c{};
    EXPECT_FALSE(r.next(c));

    std::remove(p.c_str());
}

TEST(Logger, CsvHeaderContainsKeyFields) {
    auto h = csv_header();
    EXPECT_NE(h.find("t_s"), std::string::npos);
    EXPECT_NE(h.find("truth_x"), std::string::npos);
    EXPECT_NE(h.find("rf_bearing_rad"), std::string::npos);
}

TEST(Logger, CsvRowHasCorrectColumnCount) {
    TelemetryRecord r{};
    r.t_ns = 100000000;
    r.step = 1;
    r.flags = 2;
    auto row = csv_row(r);
    int commas = 0;
    for (char c : row) if (c == ',') ++commas;
    // Header has 13 commas (14 fields).
    int hcommas = 0;
    auto h = csv_header();
    for (char c : h) if (c == ',') ++hcommas;
    EXPECT_EQ(commas, hcommas);
}

TEST(Logger, RecordSizeStable) {
    EXPECT_EQ(sizeof(TelemetryRecord), 104u);
}
