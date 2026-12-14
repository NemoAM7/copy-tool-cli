#pragma once
#include <filesystem>
#include <optional>
#include <utility>

std::optional<std::pair<std::filesystem::path, std::filesystem::path>> cli_options(int argc, char* argv[]);