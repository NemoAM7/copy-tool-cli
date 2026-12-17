#pragma once
#include "options.h"
#include <filesystem>
#include <optional>
#include <utility>

std::optional<Options> cli_options(int argc, char* argv[]);