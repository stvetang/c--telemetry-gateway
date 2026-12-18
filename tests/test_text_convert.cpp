#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <vector>

#include "gateway/parser.hpp"
#include "gateway/text_convert.hpp"

using gateway::convert_text_to_frames;
using gateway::parse_text_line;

namespace {

std::vector<gateway::Frame> parse_all(const std::string& bytes) {
    gateway::FrameParser parser;
    return parser.feed(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size());
}

}  // namespace

TEST(ParseTextLine, ParsesTypicalLine) {
    const auto s = parse_text_line("sensor: 25 actuator: 26");
    ASSERT_TRUE(s.has_value());
    EXPECT_EQ(s->sensor, 25);
    EXPECT_EQ(s->actuator, 26);
}

TEST(ParseTextLine, AcceptsCarriageReturnAndNegativeNumbers) {
    const auto s = parse_text_line("sensor: -5 actuator: 12\r");
    ASSERT_TRUE(s.has_value());
    EXPECT_EQ(s->sensor, -5);
    EXPECT_EQ(s->actuator, 12);
}

TEST(ParseTextLine, RejectsMalformedLines) {
    EXPECT_FALSE(parse_text_line("").has_value());
    EXPECT_FALSE(parse_text_line("sensor: 25").has_value());
    EXPECT_FALSE(parse_text_line("sensor: 25 actuator:").has_value());
    EXPECT_FALSE(parse_text_line("sensor: abc actuator: 1").has_value());
    EXPECT_FALSE(parse_text_line("nsor: 25 actuator: 26").has_value());  // cut off at the start
    EXPECT_FALSE(parse_text_line("sensor: 25 actuator: 26 extra").has_value());
    EXPECT_FALSE(parse_text_line("sensor: 99999999999 actuator: 1").has_value());  // overflow
}

TEST(Convert, WritesFramesWithSequentialSeq) {
    std::istringstream in("sensor: 25 actuator: 26\nsensor: 17 actuator: 24\n");
    std::ostringstream out;
    const auto stats = convert_text_to_frames(in, out);
    EXPECT_EQ(stats.lines_ok, 2u);
    EXPECT_EQ(stats.frames_written, 2u);
    EXPECT_EQ(out.str().size(), 32u);

    const auto frames = parse_all(out.str());
    ASSERT_EQ(frames.size(), 2u);
    const auto second = gateway::decode_telemetry(frames[1]);
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(second->seq, 1);
    EXPECT_EQ(second->sensor, 17);
    EXPECT_EQ(second->actuator, 24);
}

TEST(Convert, SkipsMalformedLinesAndIgnoresBlankOnes) {
    std::istringstream in("garbage\n\nsensor: 1 actuator: 2\n");
    std::ostringstream out;
    const auto stats = convert_text_to_frames(in, out);
    EXPECT_EQ(stats.lines_ok, 1u);
    EXPECT_EQ(stats.lines_skipped, 1u);  // the blank line is not counted
    EXPECT_EQ(stats.frames_written, 1u);
}

TEST(Convert, DropsUnterminatedLastLine) {
    // "actuator: 2" could be the start of "actuator: 27", so it must not be trusted.
    std::istringstream in("sensor: 1 actuator: 2\nsensor: 3 actuator: 2");
    std::ostringstream out;
    const auto stats = convert_text_to_frames(in, out);
    EXPECT_EQ(stats.lines_ok, 1u);
    EXPECT_EQ(stats.lines_skipped, 1u);
}

TEST(Convert, RepeatKeepsSequenceContinuous) {
    std::istringstream in("sensor: 1 actuator: 2\nsensor: 3 actuator: 4\n");
    std::ostringstream out;
    const auto stats = convert_text_to_frames(in, out, 3);
    EXPECT_EQ(stats.frames_written, 6u);

    const auto frames = parse_all(out.str());
    ASSERT_EQ(frames.size(), 6u);
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const auto t = gateway::decode_telemetry(frames[i]);
        ASSERT_TRUE(t.has_value());
        EXPECT_EQ(t->seq, i);
        EXPECT_EQ(t->sensor, i % 2 == 0 ? 1 : 3);  // the data repeats, the seq does not
    }
}

TEST(Convert, SequenceWrapsAfter65535) {
    std::istringstream in("sensor: 1 actuator: 2\n");
    std::ostringstream out;
    convert_text_to_frames(in, out, 65537);
    const auto frames = parse_all(out.str());
    ASSERT_EQ(frames.size(), 65537u);
    EXPECT_EQ(gateway::decode_telemetry(frames[65535])->seq, 65535);
    EXPECT_EQ(gateway::decode_telemetry(frames[65536])->seq, 0);
}
