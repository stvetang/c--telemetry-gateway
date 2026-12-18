#pragma once
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <string_view>

namespace gateway {

struct TextSample {
	std::int32_t sensor;
	std::int32_t actuator;
};

// Parses one firmare line "sensor: <int> actuator: <int>".
// A trailing "\r" or spaces are fine; anything else after the second number is rejected.
std::optional<TextSample> parse_text_line(std::string_view line);

struct ConvertStats {
	std::size_t lines_ok = 0;
	std::size_t lines_skipped = 0;	// malformed or unterminated; blank lines are ignored.
	std::size_t frames_written = 0;
};

/* Reads text lines from `in` and writes binary telemetry frames to `out`.
   Sequence numbers start at 0 and keep counting (wrapping at 65536) across
   `repeat` passes over the input, so repeated data still looks like one
   continuous stream. A final line with no newline is dropped, because a
   serial capture can be cut off mid-line and "actuator: 2" might really be "27". */
ConvertStats convert_text_to_frames(std::istream& in, std::ostream& out, std::size_t repeat = 1);

} // namespace gateway






