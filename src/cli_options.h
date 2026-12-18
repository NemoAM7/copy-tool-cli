#pragma once
#include "options.h"
#include <optional>

namespace copytool {

// Parses and validates the command line. The source must be an existing regular file and the
// destination must not exist yet; relative paths are resolved from the current directory.
// Prints the usage text (for --help) or an error message, and returns std::nullopt in both cases.
std::optional<Options> cli_options(int argc, char* argv[]);

} // namespace copytool
