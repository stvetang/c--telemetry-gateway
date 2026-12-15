#pragma once
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace gateway {

// Fixed-capacity FIFO queue. Storage is allocated once in the constructor, so push/pop never allocate.
// T must be default constructible and movable.
template <typename T>
class RingBuffer {
public:
	explicit RingBuffer(std::size_t capacity) : buf_(capacity) {
		if (capacity == 0) {
			throw std::invalid_argument("RingBuffer capacity must be > 0");
		}
	}

	// "drop newest": returns false (and stores nothing) if full.
	bool try_push(T value) {
		if (full()) return false;
		buf_[index(size_)] = std::move(value);
		++size_;
		return true;
	}

	// "drop oldest": always stores value; if full, the oldest item is overwritten. Returns true if an item was evicted.
	bool push_overwrite(T value) {
		if (full()) {
			buf_[head_] = std::move(value);	// slot of oldest item becomes newest
			head_ = index(1);
			return true;
		}
		buf_[index(size_)] = std::move(value);
		++size_;
		return false;
	}

	std::optional<T> try_pop() {
		if (empty()) return std::nullopt;
		std::optional<T> out(std::move(buf_[head_]));
		head_ = index(1);
		--size_;
		return out;
	}

	std::size_t size() const { return size_; }
	std::size_t capacity() const { return buf_.size(); }
	bool empty() const { return size_ == 0; }
	bool full() const  { return size_ == buf_.size(); }

private:
	// Slot that is 'offset' positions after the oldest item, wrapping around.
	std::size_t index(std::size_t offset) const { return (head_ + offset) % buf_.size(); }
	
	std::vector<T> buf_;
	std::size_t head_ = 0;	// index of the oldest item
	std::size_t size_ = 0; // number of items stored
};

} // namespace gateway





















