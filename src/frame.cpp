#include "gateway/frame.hpp"

#include "gateway/crc16.hpp"

namespace gateway {
namespace {

void put_u16(std::vector<std::uint8_t>& out, std::uint16_t v) {
	out.push_back(static_cast<std::uint8_t>(v & 0xFF));
	out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
}

void put_i32(std::vector<std::uint8_t>& out, std::int32_t v) {
	const auto u = static_cast<std::uint32_t>(v);
	for (int shift = 0; shift < 32; shift += 8) {
		out.push_back(static_cast<std::uint8_t>((u >> shift) & 0xFF));
	}
}

} // namespace

std::vector<std::uint8_t> encode_telemetry(const Telemetry& t) {
	std::vector<std::uint8_t> frame;
	frame.reserve(16);
	frame.push_back(kSync0);
        frame.push_back(kSync1);
        frame.push_back(kTypeTelemetry);
        frame.push_back(static_cast<std::uint8_t>(kTelemetryPayloadlen));
	put_u16(frame, t.seq);
	put_i32(frame, t.sensor);
	put_i32(frame, t.actuator);
	const std::uint16_t crc = crc16(frame.data() + 2, frame.size() - 2);
	put_u16(frame, crc);
	return frame;
}

} //namespace gateway
