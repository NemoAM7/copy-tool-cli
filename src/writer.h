#pragma once
#include "bounded_queue.h"
#include <exception>
#include <filesystem>

namespace copytool {

// Writer thread body: pops chunks from `queue` and writes them to `dst` until the queue is
// finished and drained, or aborted.
// On an open failure, a write error or an exception it calls abort() so the reader stops too.
// An exception is caught here, because one escaping a std::thread would call std::terminate,
// and is stored in `error` for the caller to report after join().
void writer(const std::filesystem::path& dst, ChunkQueue& queue, std::exception_ptr& error);

} // namespace copytool
