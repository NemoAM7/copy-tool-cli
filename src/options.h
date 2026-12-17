#pragma once
#include <filesystem>

struct Options {
	std::filesystem::path src;
	std::filesystem::path dst;
	bool benchmark = false;
};
