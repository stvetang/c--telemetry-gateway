#include "gateway/parser.hpp"

#include <cstring>

#include "gateway/crc16.hpp"

namespace gateway {
namespace {

constexpr std::size_t kHeaderLen = 4;  // sync0, sync1, type, len
constexpr std::size_t kCrcLen = 2;

std::uint16_t read_u16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}

std::int32_t read_i32(const std::uint8_t* p) {
    const std::uint32_t u = static_cast<std::uint32_t>(p[0]) |
                            (static_cast<std::uint32_t>(p[1]) << 8) |
                            (static_cast<std::uint32_t>(p[2]) << 16) |
                            (static_cast<std::uint32_t>(p[3]) << 24);
    std::int32_t v;
    std::memcpy(&v, &u, sizeof v);  // well-defined reinterpretation
    return v;
}

}  // namespace

std::vector<Frame> FrameParser::feed(const std::uint8_t* data, std::size_t len) {
    std::vector<Frame> out;
    buf_.insert(buf_.end(), data, data + len);

    std::size_t pos = 0;
    while (pos < buf_.size()) {
        const std::size_t avail = buf_.size() - pos;

        if (buf_[pos] != kSync0) {
            ++stats_.bytes_discarded;
            ++pos;
            continue;
        }
        if (avail < 2) break;  // lone 0xAA at the end: might be a sync, wait
        if (buf_[pos + 1] != kSync1) {
            ++stats_.bytes_discarded;
            ++pos;
            continue;
        }
        if (avail < kHeaderLen) break;  // need type and length

        const std::size_t payload_len = buf_[pos + 3];
        if (payload_len > kMaxPayloadLen) {
            ++stats_.bad_length;
            ++stats_.bytes_discarded;
            ++pos;
            continue;
        }

        const std::size_t total = kHeaderLen + payload_len + kCrcLen;
        if (avail < total) break;  // frame not complete yet

        const std::uint8_t* f = buf_.data() + pos;
        const std::uint16_t expected = read_u16(f + kHeaderLen + payload_len);
        const std::uint16_t actual = crc16(f + 2, 2 + payload_len);
        if (actual != expected) {
            // Do NOT skip the whole frame: the "sync" may have been noise and a
            // real frame can start inside these bytes. Drop one byte and rescan.
            ++stats_.crc_errors;
            ++stats_.bytes_discarded;
            ++pos;
            continue;
        }

        out.push_back(Frame{f[2], std::vector<std::uint8_t>(f + kHeaderLen,
                                                           f + kHeaderLen + payload_len)});
        ++stats_.frames_ok;
        pos += total;
    }

    buf_.erase(buf_.begin(), buf_.begin() + static_cast<std::ptrdiff_t>(pos));
    return out;
}

std::optional<Telemetry> decode_telemetry(const Frame& frame) {
    if (frame.type != kTypeTelemetry || frame.payload.size() != kTelemetryPayloadLen) {
        return std::nullopt;
    }
    const std::uint8_t* p = frame.payload.data();
    return Telemetry{read_u16(p), read_i32(p + 2), read_i32(p + 6)};
}

}  // namespace gateway























		
