#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "gateway/frame.hpp"

namespace gateway {

// The largest payload the parser will accept. Length field is one byte up to 255.
// A small cap bounds both memory and how long a false sync can stall us.
constexpr std::size_t kMaxPayloadLen = 64;

struct Frame {
	std::uint8_t type;
	std::vector<std::uint8_t> payload;
};

struct ParserStats  {
	std::uint64_t frames_ok = 0;
	std::uint64_t crc_errors = 0;
	std::uint64_t bad_length = 0;
	std::uint64_t bytes_discarded = 0;
};

// Streaming parser: Fed whatever bytes arrive (any chunk size, any split point) and returns every complete checksum-valid frame found.
class FrameParser {
public:
	std::vector<Frame> feed(const std::uint8_t* data, std::size_t len);

	const ParserStats& stats() const { return stats_; }
	std::size_t buffered() const { return buf_.size(); }

private:
	std::vector<std::uint8_t> buf_;
	ParserStats stats_;
};

// Interprets a frame as telemetry;  nullopt if the type or payload size is wrong.
std::optional<Telemetry> decode_telemetry(const Frame& frame);

} // namespace gateway
