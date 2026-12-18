#include <gtest/gtest.h>

#include <chrono>
#include <cstdio>
#include <fstream>
#include <numeric>
#include <sstream>
#include <vector>

#include "gateway/parser.hpp"
#include "gateway/replay_source.hpp"
#include "gateway/text_convert.hpp"

using gateway::ReplayOptions;
using gateway::ReplaySource;
using Bytes = std::vector<std::uint8_t>;

namespace {

Bytes iota_bytes(std::size_t n) {
    Bytes b(n);
    std::iota(b.begin(), b.end(), std::uint8_t{0});
    return b;
}

}  // namespace

TEST(ReplaySource, ReturnsEverythingInChunksThenZero) {
    const Bytes data = iota_bytes(100);
    ReplaySource src(data, ReplayOptions{16, 0});
    Bytes got;
    std::vector<std::size_t> sizes;
    std::uint8_t buf[64];
    for (std::size_t n; (n = src.read(buf, sizeof buf)) > 0;) {
        sizes.push_back(n);
        got.insert(got.end(), buf, buf + n);
    }
    EXPECT_EQ(got, data);
    EXPECT_EQ(sizes, (std::vector<std::size_t>{16, 16, 16, 16, 16, 16, 4}));
    EXPECT_EQ(src.read(buf, sizeof buf), 0u);  // stays at end of stream
}

TEST(ReplaySource, NeverReturnsMoreThanMaxLen) {
    ReplaySource src(iota_bytes(100), ReplayOptions{16, 0});
    std::uint8_t buf[64];
    EXPECT_EQ(src.read(buf, 5), 5u);
    EXPECT_EQ(buf[4], 4);
    EXPECT_EQ(src.read(buf, 0), 0u);
}

TEST(ReplaySource, EmptyDataIsImmediatelyEndOfStream) {
    ReplaySource src(Bytes{}, ReplayOptions{});
    std::uint8_t buf[8];
    EXPECT_EQ(src.read(buf, sizeof buf), 0u);
}

TEST(ReplaySource, ZeroChunkSizeThrows) {
    EXPECT_THROW(ReplaySource(Bytes{1, 2, 3}, ReplayOptions{0, 0}), std::invalid_argument);
}

TEST(ReplaySource, PacingEnforcesMinimumDuration) {
    // 100 bytes at 1000 bytes/s must take about 100 ms. Only a lower bound is
    // asserted: sleeping can overshoot on a busy machine, but never undershoot.
    ReplaySource src(iota_bytes(100), ReplayOptions{10, 1000});
    std::uint8_t buf[64];
    const auto t0 = std::chrono::steady_clock::now();
    while (src.read(buf, sizeof buf) > 0) {
    }
    const auto elapsed = std::chrono::steady_clock::now() - t0;
    EXPECT_GE(elapsed, std::chrono::milliseconds(95));
}

TEST(ReplaySource, ReadFileRoundTripAndMissingFile) {
    const std::string path = testing::TempDir() + "gateway_replay_test.bin";
    const Bytes data = iota_bytes(50);
    {
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(data.size()));
    }
    const auto loaded = gateway::read_file(path);
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(*loaded, data);
    std::remove(path.c_str());

    EXPECT_FALSE(gateway::read_file(path).has_value());
}

TEST(EndToEnd, RealCaptureLinesSurviveTextToBinaryToChunksToParser) {
    // First lines of a real STM32 capture, pushed through the whole chain.
    const std::string text =
        "sensor: 25 actuator: 26\n"
        "sensor: 17 actuator: 24\n"
        "sensor: 21 actuator: 24\n"
        "sensor: 28 actuator: 24\n"
        "sensor: 35 actuator: 26\n";
    const int expected_sensor[] = {25, 17, 21, 28, 35};
    const int expected_actuator[] = {26, 24, 24, 24, 26};

    std::istringstream in(text);
    std::ostringstream out;
    gateway::convert_text_to_frames(in, out);
    const std::string bin = out.str();
    ReplaySource src(Bytes(bin.begin(), bin.end()), ReplayOptions{7, 0});  // 7 does not divide 16

    gateway::FrameParser parser;
    std::vector<gateway::Frame> frames;
    std::uint8_t buf[64];
    for (std::size_t n; (n = src.read(buf, sizeof buf)) > 0;) {
        for (auto& f : parser.feed(buf, n)) frames.push_back(std::move(f));
    }

    ASSERT_EQ(frames.size(), 5u);
    for (std::size_t i = 0; i < 5; ++i) {
        const auto t = gateway::decode_telemetry(frames[i]);
        ASSERT_TRUE(t.has_value());
        EXPECT_EQ(t->seq, i);
        EXPECT_EQ(t->sensor, expected_sensor[i]);
        EXPECT_EQ(t->actuator, expected_actuator[i]);
    }
    EXPECT_EQ(parser.stats().crc_errors, 0u);
    EXPECT_EQ(parser.stats().bytes_discarded, 0u);
}
