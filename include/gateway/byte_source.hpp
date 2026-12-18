#pragma once
#include <cstddef>
#include <cstdint>

namespace gateway {

// Anything that produces a stream of bytes. The pipeline depends on this interface, not a concrete source.
class ByteSource {
public:
	virtual ~ByteSource() = default;

	// Reads up to max_len bytes into buf, blocking if the source is paced.
	// Returns the number of bytes read, or 0 at end of stream (or if max_len is 0).
	virtual std::size_t read(std::uint8_t* buf, std::size_t max_len) = 0;
};

} // namespace gateway
