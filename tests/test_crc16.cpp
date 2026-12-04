#include <gtest/gtest.h>
#include "gateway/crc16.hpp"

TEST(Crc16, StatndardCheckValue) {
	const std::uint8_t data[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
	EXPECT_EQ(gateway::crc16(data, sizeof data), 0x29B1);
}

TEST(Crc16, EmptyInputIsInitValue) {
	EXPECT_EQ(gateway::crc16(nullptr, 0), 0xFFFF);
}
