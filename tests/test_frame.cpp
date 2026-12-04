#include <gtest/gtest.h>
#include <vector>
#include "gateway/frame.hpp"

using gateway::Telemetry;

TEST(Frame, EncodesKnownTelemetry) {
	const std::vector<std::uint8_t> expected = {
		0xAA, 0x55, 0x01, 0x0A,
		0x01, 0x00,
		0x64, 0x00, 0x00, 0x00,
		0x32, 0x00, 0x00, 0x00,
		0xA0, 0xA9};
	EXPECT_EQ(gateway::encode_telemetry(Telemetry{1, 100, 50}), expected);
}

TEST(Frame, EncodesNegativeValuesAsTwosComplement) {
	const std::vector<std::uint8_t> expected = {
		0xAA, 0x55, 0x01, 0x0A,
		0x07, 0x00,
		0xFE, 0xFF, 0xFF, 0xFF,
		0x00, 0x08, 0x00, 0x00,
		0x17, 0x48};
	EXPECT_EQ(gateway::encode_telemetry(Telemetry{7, -2, 2048}), expected);
}

TEST(Frame, IsAlwaysSixteenBytes) {
	EXPECT_EQ(gateway::encode_telemetry(Telemetry{0, 0, 0}).size(), 16u);
}

