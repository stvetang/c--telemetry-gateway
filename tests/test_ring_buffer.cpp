#include <gtest/gtest.h>

#include <deque>
#include <memory>
#include <random>

#include "gateway/ring_buffer.hpp"

using gateway::RingBuffer;

TEST(RingBuffer, StartsEmpty) {
	RingBuffer<int> rb(3);
	EXPECT_TRUE(rb.empty());
	EXPECT_FALSE(rb.full());
	EXPECT_EQ(rb.size(), 0u);
	EXPECT_EQ(rb.capacity(), 3u);
	EXPECT_FALSE(rb.try_pop().has_value());
}

TEST(RingBuffer, ZeroCapacityThrows) {
    EXPECT_THROW(RingBuffer<int>(0), std::invalid_argument);
}

TEST(RingBuffer, PopsInFifoOrder) {
	RingBuffer<int> rb(3);
	EXPECT_TRUE(rb.try_push(1));
	EXPECT_TRUE(rb.try_push(2));
	EXPECT_TRUE(rb.try_push(3));
	EXPECT_TRUE(rb.full());
	EXPECT_EQ(rb.try_pop().value(), 1);
	EXPECT_EQ(rb.try_pop().value(), 2);
	EXPECT_EQ(rb.try_pop().value(), 3);
	EXPECT_TRUE(rb.empty());
}

TEST(RingBuffer, TryPushRejectsWhenFullAndKeepsContents) {
	RingBuffer<int> rb(2);
	EXPECT_TRUE(rb.try_push(1));
	EXPECT_TRUE(rb.try_push(2));
	EXPECT_FALSE(rb.try_push(3));
	EXPECT_EQ(rb.size(), 2u);
	EXPECT_EQ(rb.try_pop().value(), 1);
        EXPECT_EQ(rb.try_pop().value(), 2);
}

TEST(RingBuffer, PushOverwriteEvictsOldest) {
	RingBuffer<int> rb(3);
	EXPECT_FALSE(rb.push_overwrite(1));
        EXPECT_FALSE(rb.push_overwrite(2));
        EXPECT_FALSE(rb.push_overwrite(3));
	EXPECT_TRUE(rb.push_overwrite(4));	// evicts 1
	EXPECT_TRUE(rb.push_overwrite(5));	// evicts 2
	EXPECT_EQ(rb.size(), 3u);
	EXPECT_EQ(rb.try_pop().value(), 3);
	EXPECT_EQ(rb.try_pop().value(), 4);
	EXPECT_EQ(rb.try_pop().value(), 5);
}

TEST(RingBuffer, WrapsAroundManyTimes) {
	RingBuffer<int> rb(3);
	for (int i = 0; i < 100; ++i) {
		ASSERT_TRUE(rb.try_push(i));
		ASSERT_EQ(rb.try_pop().value(), i);
	}
	EXPECT_TRUE(rb.empty());
}

TEST(RingBuffer, WorksWithMoveOnlyTypes) {
	RingBuffer<std::unique_ptr<int>> rb(2);
	EXPECT_TRUE(rb.try_push(std::make_unique<int>(7)));
        EXPECT_TRUE(rb.try_push(std::make_unique<int>(8)));
	auto first = rb.try_pop();
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ(**first, 7);
}

TEST(RingBuffer, MacthesDequeModelUnderRandomOperations) {
	constexpr std::size_t kCap = 7;
	std::mt19937 rng(2024);
	RingBuffer<int> rb(kCap);
	std::deque<int> model;
	int next = 0;
	int full_hits = 0;
	int empty_hits = 0;
	
	for (int i = 0; i < 20000; ++i) {
		switch (rng() % 4) {
			case 0: {
				const bool ok = rb.try_push(next);
				if (model.size() < kCap) {
					EXPECT_TRUE(ok);
					model.push_back(next);
				} else { 
					EXPECT_FALSE(ok);
					++full_hits;
				}
				++next;
				break;
			}
			case 1: {
				const bool evicted =  rb.push_overwrite(next);
				if (model.size() == kCap) {
					EXPECT_TRUE(evicted);
					model.pop_front();
					++full_hits;
				} else {
					EXPECT_FALSE(evicted);
				}
				model.push_back(next);
				++next;
				break;
			}
			default: {
				auto got = rb.try_pop();
				if (model.empty()) {
					EXPECT_FALSE(got.has_value());
					++empty_hits;
				} else {
					ASSERT_TRUE(got.has_value());
					EXPECT_EQ(*got, model.front());
					model.pop_front();
				}
			}
		}
		ASSERT_EQ(rb.size(), model.size());
	}
	EXPECT_GT(full_hits, 100);	// the test really exercised full and empty
	EXPECT_GT(empty_hits, 100);
}




































































