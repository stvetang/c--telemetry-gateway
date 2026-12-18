#include "gateway/text_convert.hpp"

#include <charconv>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

#include "gateway/frame.hpp"

namespace gateway {
namespace {

bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

void skip_spaces(std::string_view& s) {
    while (!s.empty() && is_space(s.front())) s.remove_prefix(1);
}

bool consume(std::string_view& s, std::string_view prefix) {
    if (s.substr(0, prefix.size()) != prefix) return false;
    s.remove_prefix(prefix.size());
    return true;
}

bool read_int(std::string_view& s, std::int32_t& out) {
    const char* first = s.data();
    const char* last = s.data() + s.size();
    const auto result = std::from_chars(first, last, out);
    if (result.ec != std::errc()) return false;  // not a number, or out of range
    s.remove_prefix(static_cast<std::size_t>(result.ptr - first));
    return true;
}

bool is_blank(std::string_view s) {
    skip_spaces(s);
    return s.empty();
}

}  // namespace

std::optional<TextSample> parse_text_line(std::string_view line) {
    std::string_view s = line;
    TextSample out{0, 0};
    skip_spaces(s);
    if (!consume(s, "sensor:")) return std::nullopt;
    skip_spaces(s);
    if (!read_int(s, out.sensor)) return std::nullopt;
    skip_spaces(s);
    if (!consume(s, "actuator:")) return std::nullopt;
    skip_spaces(s);
    if (!read_int(s, out.actuator)) return std::nullopt;
    skip_spaces(s);
    if (!s.empty()) return std::nullopt;  // trailing junk
    return out;
}

ConvertStats convert_text_to_frames(std::istream& in, std::ostream& out, std::size_t repeat) {
    ConvertStats stats;
    std::vector<TextSample> samples;

    std::string line;
    while (std::getline(in, line)) {
        const bool unterminated = in.eof();  // getline hit end of input before a '\n'
        if (is_blank(line)) continue;
        if (unterminated) {
            ++stats.lines_skipped;
            break;
        }
        if (const auto sample = parse_text_line(line)) {
            samples.push_back(*sample);
            ++stats.lines_ok;
        } else {
            ++stats.lines_skipped;
        }
    }

    std::uint16_t seq = 0;
    for (std::size_t pass = 0; pass < repeat; ++pass) {
        for (const TextSample& sample : samples) {
            const auto frame = encode_telemetry(Telemetry{seq++, sample.sensor, sample.actuator});
            out.write(reinterpret_cast<const char*>(frame.data()),
                      static_cast<std::streamsize>(frame.size()));
            ++stats.frames_written;
        }
    }
    return stats;
}

}  // namespace gateway
