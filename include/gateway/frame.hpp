#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace gateway {

constexpr std::uint8_t kSync0 = 0xAA;
constexpr std::uint8_t kSync1 = 0x55;
constexpr std::uint8_t kTypeTelemetry = 0x01;
constexpr std::size_t kTelemetryPayloadlen = 10;

struct Telemetry {
	std::uint16_t seq;
	std::int32_t sensor;
	std::int32_t actuator;
};

//Builds one complete frame: sync, type, length, payload, CRC-16.
std::vector<std::uint8_t> encode_telemetry(const Telemetry& t);

} //namespace gateway
