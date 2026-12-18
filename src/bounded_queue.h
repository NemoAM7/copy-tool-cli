#pragma once
#include "config.h"
#include <condition_variable>
#include <cstddef>
#include <ios>
#include <mutex>
#include <utility>
#include <vector>

namespace copytool {

// Fixed-capacity, blocking, thread-safe ring buffer that hands chunks from one producer
// thread to one consumer thread.
// Each slot holds a buffer and the number of valid bytes in it. push() and pop() swap
// buffers with the caller's instead of copying, so nothing is allocated after construction.
template <std::size_t capacity>
class Queue {
public:
	Queue() = default;
	Queue(const Queue&) = delete;
	Queue& operator=(const Queue&) = delete;

	// Blocks while the queue is full. Swaps `chunk` into the queue (the caller gets a recycled
	// buffer back) and records `bytes` as its valid length.
	// Returns false, without pushing, if the queue was aborted.
	bool push(std::vector<char>& chunk, std::streamsize bytes) {
		std::unique_lock lock(mtx_);
		cv_.wait(lock, [this]() { return count_ != capacity || aborted_; });

		if (aborted_) return false;

		buffer_[head_].first = bytes;
		chunk.swap(buffer_[head_].second);

		count_++;
		head_ = (head_ + 1) % capacity;

		lock.unlock();
		cv_.notify_all();

		return true;
	}

	// Blocks while the queue is empty. Swaps the oldest chunk into `chunk` and sets `bytes`
	// to its valid length.
	// Returns false if the queue was aborted, or if it is finished and fully drained.
	bool pop(std::vector<char>& chunk, std::streamsize& bytes) {
		std::unique_lock lock(mtx_);
		cv_.wait(lock, [this]() { return count_ != 0 || aborted_ || finished_; });

		if (aborted_ || (finished_ && count_ == 0)) return false;

		bytes = buffer_[tail_].first;
		chunk.swap(buffer_[tail_].second);

		count_--;
		tail_ = (tail_ + 1) % capacity;

		lock.unlock();
		cv_.notify_all();

		return true;
	}

	// Signals that no more chunks will be pushed. The consumer still receives what is queued.
	void finish() {
		std::unique_lock lock(mtx_);
		finished_ = true;
		lock.unlock();
		cv_.notify_all();
	}

	// Stops both sides: blocked and future push() and pop() calls return false, and chunks
	// still queued are discarded.
	void abort() {
		std::unique_lock lock(mtx_);
		aborted_ = true;
		lock.unlock();
		cv_.notify_all();
	}

	bool is_finished() const {
		std::unique_lock lock(mtx_);
		return finished_;
	}

	bool is_aborted() const {
		std::unique_lock lock(mtx_);
		return aborted_;
	}

private:
	std::size_t count_ = 0;
	std::vector<std::pair<std::streamsize, std::vector<char>>> buffer_{ buffer_size, std::pair<std::streamsize, std::vector<char>>{0, std::vector<char>(chunk_size)} };
	std::size_t head_ = 0;
	std::size_t tail_ = 0;

	bool aborted_{ false };
	bool finished_{ false };
	mutable std::mutex mtx_;
	std::condition_variable cv_;
};

// The queue type shared by the reader and the writer.
using ChunkQueue = Queue<buffer_size>;

} // namespace copytool
