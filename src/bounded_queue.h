#pragma once
#include "config.h"
#include <mutex>
#include <condition_variable>
#include <vector>
#include <utility>
#include <ios>
#include <cstddef>

template <std::size_t capacity>
class Queue {
public:
	Queue() = default;
	Queue(const Queue&) = delete;
	Queue& operator=(const Queue&) = delete;

	bool push(std::vector<char>& chunk, const std::streamsize& chunk_sz) {
		std::unique_lock lock(mtx);
		cv.wait(lock, [this]() { return count != capacity || is_aborted; });

		if (is_aborted) return false;

		buffer_[head].first = chunk_sz;
		chunk.swap(buffer_[head].second);

		count++;
		head = (head + 1) % capacity;

		lock.unlock();
		cv.notify_all();

		return true;
	}

	bool pop(std::vector<char>& chunk, std::streamsize& chunk_sz) {
		std::unique_lock lock(mtx);
		cv.wait(lock, [this]() { return count != 0 || is_aborted || is_finished; });

		if (is_aborted || (is_finished && count == 0)) return false;

		chunk_sz = buffer_[tail].first;
		chunk.swap(buffer_[tail].second);

		count--;
		tail = (tail + 1) % capacity;

		lock.unlock();
		cv.notify_all();

		return true;
	}

	void finish() {
		std::unique_lock lock(mtx);

		is_finished = true;
		lock.unlock();
		cv.notify_all();
	}
	void abort() {
		std::unique_lock lock(mtx);
		is_aborted = true;
		lock.unlock();
		cv.notify_all();
	}

	bool isFinished() const {
		std::unique_lock lock(mtx);
		return is_finished;
	}

	bool isAborted() const {
		std::unique_lock lock(mtx);
		return is_aborted;
	}

private:
	std::size_t count = 0;
	std::vector<std::pair<std::streamsize, std::vector<char>>> buffer_{ buffer_size, std::pair<std::streamsize, std::vector<char>>{0, std::vector<char>(chunk_size)} };
	std::size_t head = 0;
	std::size_t tail = 0;

	bool is_aborted{ false };
	bool is_finished{ false };
	mutable std::mutex mtx;
	std::condition_variable cv;
};