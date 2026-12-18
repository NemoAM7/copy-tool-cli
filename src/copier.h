#pragma once
#include <filesystem>

namespace copytool {

enum class CopyResult { success, failure };

// Copies `src` to `dst` with a reader thread and a writer thread joined by a bounded queue.
// Blocks until both threads have finished. Errors, including exceptions thrown inside the
// threads, are printed to stderr and reported as CopyResult::failure.
CopyResult copier(const std::filesystem::path& src, const std::filesystem::path& dst);

} // namespace copytool
