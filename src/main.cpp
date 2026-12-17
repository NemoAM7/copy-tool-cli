// main.cpp : Defines the entry point for the application.
//
#include "copier.h"
#include "cli_options.h"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <optional>

int run_benchmark(const Options& opts) {
	std::filesystem::path std_dst = opts.dst;
	std_dst += ".std";

	std::cout << "Running benchmark\n"
		<< "  std::filesystem::copy -> " << std_dst.string() << "\n"
		<< "  copy-tool-cli              -> " << opts.dst.string() << "\n";

	auto s1 = std::chrono::steady_clock::now();
	std::filesystem::copy(opts.src, std_dst);
	auto e1 = std::chrono::steady_clock::now();

	auto s2 = std::chrono::steady_clock::now();
	int exit_code = copier(opts.src, opts.dst);
	auto e2 = std::chrono::steady_clock::now();

	auto d1 = std::chrono::duration_cast<std::chrono::microseconds>(e1 - s1).count();
	auto d2 = std::chrono::duration_cast<std::chrono::microseconds>(e2 - s2).count();

	std::cout << "Elapsed time (std::filesystem::copy): " << d1 << " us\n";
	std::cout << "Elapsed time (copy-tool-cli): " << d2 << " us\n";

	return exit_code;
}

int main(int argc, char* argv[])
{
	try {
		auto options = cli_options(argc, argv);
		if (options == std::nullopt) return 1;

		if (options->benchmark) return run_benchmark(*options);

		return copier(options->src, options->dst);
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return 1;
	}
	catch (...) {
		std::cerr << "Unknown Exception Occurred" << std::endl;
		return 1;
	}
}
