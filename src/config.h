#pragma once
#include <cstddef>

namespace copytool {

// Number of chunks the queue can hold between the reader and the writer.
constexpr std::size_t buffer_size = 4;

// Size in bytes of one chunk read from the source file.
constexpr std::size_t chunk_size = 1024 * 1024 * 1;

} // namespace copytool
