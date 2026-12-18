#pragma once
#include "bounded_queue.h"
#include <exception>
#include <filesystem>

namespace copytool {

// Reader thread body: reads `src` in chunks and pushes them into `queue`, then calls finish().
// On an open failure, a read error or an exception it calls abort() so the writer stops too.
// An exception is caught here, because one escaping a std::thread would call std::terminate,
// and is stored in `error` for the caller to report after join().
void reader(const std::filesystem::path& src, ChunkQueue& queue, std::exception_ptr& error);

} // namespace copytool
