// copy-tool-cli.cpp : Defines the entry point for the application.
//

#include "copy-tool-cli.h"
#include <filesystem>

namespace fs = std::filesystem;

int main(int argc, char *argv[])
{
	if (argc != 3) {
		std::cerr << "Usage: " << argv[0] << " <source> <destination>" << '\n';
		return 1;
	}
	
	fs::path cwd = fs::current_path();
	fs::path src = cwd / argv[1];
	fs::path dst = cwd / argv[2];

	if (!fs::exists(src)) {
		std::cerr << "Source path \"" << src.string() << "\" doesn't exist" << '\n';
		return 1;
	}

	if (!fs::is_regular_file(src)) {
		std::cerr << "Source path \"" << src.string() << "\" is not a regular file" << '\n';
		return 1;
	}

	if (fs::exists(dst)) {
		std::cerr << "Destination path \"" << dst.string() << "\" already exists" << '\n';
		return 1;
	}

	

	return 0;
}