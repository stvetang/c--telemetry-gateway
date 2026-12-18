#include "gateway/replay_source.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <thread>

namespace gateway {

ReplaySource::ReplaySource(std::vector<std::uint8_t> data, ReplayOptions options)
	: data_(std::move(data)), options_(options) {
	if (options_.chunk_size == 0) {
		throw std::invalid_argument("ReplayOptions::chunk_size must be > 0");
	}
}

std::size_t ReplaySource::read(std::uint8_t* buf, std::size_t max_len) {
	const std::size_t remaining = data_.size() - pos_;
	const std::size_t n = std::min({max_len, options_.chunk_size, remaining});
	if (n == 0) return 0;

	if (options_.bytes_per_second > 0) {
		if (!started_) {
			start_ = Clock::now();
			started_ = true;
		}
		// A chunk "arrives once its last byte would have been sent.
		// Computing the deadline from the start time means timing errors never accumulate into drift.
		const std::uint64_t bytes_after = pos_ + n;
		const auto offset = 
			std::chrono::nanoseconds(bytes_after * 1000000000ULL / options_.bytes_per_second);
		std::this_thread::sleep_until(start_ + offset);
	}

	std::copy_n(data_.begin()  + static_cast<std::ptrdiff_t>(pos_), n, buf);
	pos_ += n;
	return n;
}

std::optional<std::vector<std::uint8_t>> read_file(const std::string& path) {
	std::ifstream file(path, std::ios::binary);
	if (!file) return std::nullopt;
	return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(file)),
					  std::istreambuf_iterator<char>());
}

} // namespace gateway










