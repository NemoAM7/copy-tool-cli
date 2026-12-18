#pragma once
#include <filesystem>

namespace copytool {

// The validated command-line options.
struct Options {
	std::filesystem::path src;
	std::filesystem::path dst;
	bool benchmark = false;
};

} // namespace copytool
