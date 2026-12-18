// Entry point: parses the command line, runs the copy, and turns the result into an exit code.
#include "cli_options.h"
#include "config.h"
#include "copier.h"
#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>


int to_exit_code(copytool::CopyResult result) {
	return result == copytool::CopyResult::success ? 0 : 1;
}

// Development option (-b): copies the file twice, once with std::filesystem::copy and once
// with the two-thread copier, and prints how long each took. Each copy writes to its own
// destination so neither affects the other.
int run_benchmark(const copytool::Options& opts) {
	std::clog << "Chunks_size:" << copytool::chunk_size << std::endl;

	std::filesystem::path std_dst = opts.dst;
	std_dst += ".std";

	std::cout << "Running benchmark\n"
		<< "  std::filesystem::copy -> " << std_dst.string() << "\n"
		<< "  copy-tool-cli              -> " << opts.dst.string() << "\n";

	auto s1 = std::chrono::steady_clock::now();
	std::filesystem::copy(opts.src, std_dst);
	auto e1 = std::chrono::steady_clock::now();

	auto s2 = std::chrono::steady_clock::now();
	copytool::CopyResult result = copytool::copier(opts.src, opts.dst);
	auto e2 = std::chrono::steady_clock::now();

	auto d1 = std::chrono::duration_cast<std::chrono::microseconds>(e1 - s1).count();
	auto d2 = std::chrono::duration_cast<std::chrono::microseconds>(e2 - s2).count();

	std::cout << "Elapsed time (std::filesystem::copy): " << d1 << " us\n";
	std::cout << "Elapsed time (copy-tool-cli): " << d2 << " us\n";

	return to_exit_code(result);
}


int main(int argc, char* argv[])
{
	try {
		auto options = copytool::cli_options(argc, argv);
		if (options == std::nullopt) return 1;

		if (options->benchmark) return run_benchmark(*options);

		return to_exit_code(copytool::copier(options->src, options->dst));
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
