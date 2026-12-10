#include <gtest/gtest.h>

#include <random>
#include <vector>

#include "gateway/frame.hpp"
#include "gateway/parser.hpp"

using gateway::Frame;
using gateway::FrameParser;
using gateway::Telemetry;
using Bytes = std::vector<std::uint8_t>;

namespace {

Bytes make(std::uint16_t seq, std::int32_t sensor, std::int32_t actuator) {
	return gateway::encode_telemetry(Telemetry{seq, sensor, actuator});
}

void append(Bytes& dst, const Bytes& src) { dst.insert(dst.end(), src.begin(), src.end()); }

std::vector<Frame> feed(FrameParser& p, const Bytes& b) { return p.feed(b.data(), b.size()); }

Telemetry decode(const Frame& f) {
	auto t = gateway::decode_telemetry(f);
	EXPECT_TRUE(t.has_value());
	return t.value_or(Telemetry{0, 0, 0});
}

} //namespace

TEST(Parser, ParsesSingleFrame) {
	FrameParser p;
	auto frames = feed(p, make(1, 100, 50));
	ASSERT_EQ(frames.size(), 1u);
	const Telemetry t = decode(frames[0]);
	EXPECT_EQ(t.seq, 1);
	EXPECT_EQ(t.sensor, 100);
	EXPECT_EQ(t.actuator, 50);
	EXPECT_EQ(p.stats().frames_ok, 1u);
	EXPECT_EQ(p.buffered(), 0u);
}

TEST(Parser, ParsesBackToBackFramesIncludingNegativeValues) {
	Bytes stream;
	append(stream, make(1, 10, 20));
	append(stream, make(2, -2, 2048));
	append(stream, make(3, -2147483647 - 1, 2147483647));
	FrameParser p;
	auto frames = feed(p, stream);
	ASSERT_EQ(frames.size(), 3u);
	EXPECT_EQ(decode(frames[1]).sensor, -2);
	EXPECT_EQ(decode(frames[2]).sensor, -2147483647 - 1);
	EXPECT_EQ(decode(frames[2]).actuator, 2147483647);
}

TEST(Parser, HandlesEverySplitPoint) {
	Bytes stream;
	for (std::uint16_t i = 1; i <= 3; ++i) append(stream, make(i, i * 100, i * 10));
	for (std::size_t split = 0; split <= stream.size(); ++split) {
		FrameParser p;
		auto a = p.feed(stream.data(), split);
		auto b = p.feed(stream.data() + split, stream.size() - split);
		ASSERT_EQ(a.size() + b.size(), 3u) << "split at " << split;
		EXPECT_EQ(p.stats().crc_errors, 0u) << "split at " << split;
		EXPECT_EQ(p.stats().bytes_discarded, 0u) << "split at " << split;
	}
}

TEST(Parser, HandlesOneByteAtATime) {
	Bytes stream;
	for (std::uint16_t i = 1; i <= 3; ++i) append(stream, make(i, i, i));
	FrameParser p;
	std::vector<Frame> all;
	for (std::uint8_t byte : stream) {
		auto got = p.feed(&byte, 1);
		all.insert(all.end(), got.begin(), got.end());
	}
	ASSERT_EQ(all.size(), 3u);
	EXPECT_EQ(decode(all[2]).seq, 3);
}

TEST(Parser, SkipsLeadingNoise) {
	Bytes stream = {0x00, 0xAA, 0x13, 0xAA, 0xAA, 0xAA, 0x7F}; // includes stray 0xAAs
	const std::size_t noise = stream.size();
	append(stream, make(9, 1, 2));
	FrameParser p;
	auto frames = feed(p, stream);
	ASSERT_EQ(frames.size(), 1u);
	EXPECT_EQ(decode(frames[0]).seq, 9);
	EXPECT_EQ(p.stats().bytes_discarded, noise);
}

TEST(Parser, RejectsBadChecksumAndRecovers) {
	Bytes bad = make(1, 100, 50);
	bad[6] ^= 0x01;	// flip one payload bit
	Bytes stream = bad;
	append(stream, make(2, 200, 60));
	FrameParser p;
	auto frames = feed(p, stream);
	ASSERT_EQ(frames.size(), 1u);	
	EXPECT_EQ(decode(frames[0]).seq, 2);
	EXPECT_EQ(p.stats().crc_errors, 1u);
	EXPECT_EQ(p.stats().frames_ok, 1u);
}

TEST(Parser, FalseSyncDoesNotHideRealFrame) {
	// Noise that looks like a header (AA 55, type, len=10) swallows the start of a real frame.
	// A parser that skipped a whole frame on CRC failure would lose it.
	Bytes stream = {0xAA, 0x55, 0x01, 0x0A};
	append(stream, make(5, 55, 66));
	FrameParser p;
	auto frames = feed(p, stream);
	ASSERT_EQ(frames.size(), 1u);
	EXPECT_EQ(decode(frames[0]).seq, 5);
	EXPECT_EQ(decode(frames[0]).actuator, 66);
}

TEST(Parser, RejectsOversizedLengthAndRecovers) {
	Bytes stream = {0xAA, 0x55, 0x01, 0xFF};
	append(stream, make(4, 4, 4));
	FrameParser p;
	auto frames = feed(p, stream);
	ASSERT_EQ(frames.size(), 1u);
	EXPECT_EQ(p.stats().bad_length, 1u);
}

TEST(Parser, BufferStaysBoundedOnNoise) {
	std::mt19937 rng(12345);
	Bytes noise(100000);
	for (auto& b : noise) b = static_cast<std::uint8_t>(rng());
	FrameParser p;
	feed(p, noise);
	EXPECT_LT(p.buffered(), 70u);	// header + max payload + crc
	Bytes aa(100000, 0xAA);
	feed(p, aa);
	EXPECT_LT(p.buffered(), 70u);
}

TEST(Decode, RejectsWrongTypeOrLength) {
	EXPECT_FALSE(gateway::decode_telemetry(Frame{0x02, Bytes(10, 0)}).has_value());
	EXPECT_FALSE(gateway::decode_telemetry(Frame{0x01, Bytes(3, 0)}).has_value());
}






































































