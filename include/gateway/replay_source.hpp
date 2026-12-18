#pragma once
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "gateway/byte_source.hpp"

namespace gateway {

struct ReplayOptions {
    std::size_t chunk_size = 16;          // most bytes returned per read()
    std::uint64_t bytes_per_second = 0;   // 0 = no pacing, as fast as possible
};

// Replays a recorded byte stream in fixed-size chunks, optionally paced to
// mimic a slow serial link (115200 baud is about 11520 bytes/s).
class ReplaySource : public ByteSource {
public:
    explicit ReplaySource(std::vector<std::uint8_t> data, ReplayOptions options = {});

    std::size_t read(std::uint8_t* buf, std::size_t max_len) override;

private:
    using Clock = std::chrono::steady_clock;

    std::vector<std::uint8_t> data_;
    ReplayOptions options_;
    std::size_t pos_ = 0;
    bool started_ = false;
    Clock::time_point start_{};
};

// Loads a whole file; nullopt if it cannot be opened.
std::optional<std::vector<std::uint8_t>> read_file(const std::string& path);

}  // namespace gateway
