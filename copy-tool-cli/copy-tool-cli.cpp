// copy-tool-cli.cpp : Defines the entry point for the application.
//

#include "copy-tool-cli.h"
#include <boost/program_options.hpp>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;
namespace po = boost::program_options;

int main(int argc, char *argv[])
{
	po::options_description visible("Options");
	visible.add_options()
		("help,h", "show this help message");

	po::options_description hidden("Positional");
	hidden.add_options()
		("source", po::value<std::string>()->required(), "source file")
		("destination", po::value<std::string>()->required(), "destination file");

	po::options_description all;
	all.add(visible).add(hidden);

	po::positional_options_description positional;
	positional.add("source", 1);
	positional.add("destination", 1);

	po::variables_map vm;
	try {
		po::store(po::command_line_parser(argc, argv)
			.options(all).positional(positional).run(), vm);

		if (vm.count("help")) {
			std::cout << "Usage: " << argv[0] << " [options] <source> <destination>\n"
				<< visible << '\n';
			return 0;
		}
		po::notify(vm);
	}
	catch (const po::error& e) {
		std::cerr << "Error: " << e.what() << '\n'
			<< "Usage: " << argv[0] << " [options] <source> <destination>\n"
			<< visible << '\n';
		return 1;
	}

	fs::path cwd = fs::current_path();
	fs::path src = cwd / vm["source"].as<std::string>();
	fs::path dst = cwd / vm["destination"].as<std::string>();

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
