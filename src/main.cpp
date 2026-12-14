// main.cpp : Defines the entry point for the application.
//
#include "copier.h"
#include "cli_options.h"
#include <optional>




int main(int argc, char* argv[])
{
	auto paths = cli_options(argc, argv);

	if (paths == std::nullopt) return 1;
	auto& [src, dst] = paths.value();

	return copier(src, dst);
}
