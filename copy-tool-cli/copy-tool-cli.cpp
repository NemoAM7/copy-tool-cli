// copy-tool-cli.cpp : Defines the entry point for the application.
//

#include "copy-tool-cli.h"
#include <boost/program_options.hpp>
#include <filesystem>
#include <string>
#include <fstream>
#include <thread>
#include <mutex>
#include <array>
#include <iostream>
#include <optional>
#include <condition_variable>

namespace fs = std::filesystem;
namespace po = boost::program_options;

constexpr std::size_t buffer_size = 4;
constexpr std::size_t chunk_size = 1024 * 32;


template <size_t capacity>
class Queue {
public:
	Queue() = default;
	Queue(const Queue&) = delete;
	Queue& operator=(const Queue&) = delete;

	bool push(std::vector<char>& chunk, const std::streamsize& chunk_sz) {
		std::unique_lock lock(mtx);
		cv.wait(lock, [this]() { return count != capacity || is_aborted; });

		if (is_aborted) return false;

		buffer_[head].first = chunk_sz;
		chunk.swap(buffer_[head].second);

		count++;
		head = (head + 1) % capacity;

		lock.unlock();
		cv.notify_all();

		return true;
	}

	bool pop(std::vector<char>& chunk, std::streamsize& chunk_sz) {
		std::unique_lock lock(mtx);
		cv.wait(lock, [this]() { return count != 0 || is_aborted || is_finished; });

		if (is_aborted || (is_finished && count == 0)) return false;

		chunk_sz = buffer_[tail].first;
		chunk.swap(buffer_[tail].second);
		
		count--;
		tail = (tail + 1) % capacity;

		lock.unlock();
		cv.notify_all();

		return true;
	}

	void finish() {
		std::unique_lock lock(mtx);

		is_finished = true;
		lock.unlock();
		cv.notify_all();
	}
	void abort() {
		std::unique_lock lock(mtx);
		is_aborted = true;
		lock.unlock();
		cv.notify_all();
	}

	bool isFinished() const {
		std::unique_lock lock(mtx);
		return is_finished;
	}

	bool isAborted() const {
		std::unique_lock lock(mtx);
		return is_aborted;
	}

private:
	std::size_t count = 0;
	std::vector<std::pair<std::streamsize, std::vector<char>>> buffer_{ buffer_size, std::pair<std::streamsize, std::vector<char>>{0, std::vector<char>(chunk_size)} };
	std::size_t head = 0;
	std::size_t tail = 0;

	bool is_aborted{ false };
	bool is_finished{ false };
	mutable std::mutex mtx;
	std::condition_variable cv;
};


void reader(const fs::path& src, Queue<buffer_size>& buffer) {
	std::ifstream inFile(src, std::ios::binary);

	if (!inFile.is_open()) {
		buffer.abort();
		std::cerr << "Failed to open source path \"" << src.string() << "\"" << '\n';
		return;
	}
	
	std::vector<char> ch(chunk_size);
	std::streamsize chunk_sz;
	while (inFile.read(ch.data(), ch.size()) || inFile.gcount() > 0) {
		//std::cout << "READ" << std::endl;
		//for (int i = 0; i < ch.size(); i++) {
		//	std::cout << ch[i];
		//}
		chunk_sz = inFile.gcount();
		if(!buffer.push(ch, chunk_sz)) break;
	}
	buffer.finish();
}

void writer(const fs::path& dst, Queue<buffer_size>& buffer) {
	std::ofstream outFile(dst, std::ios::binary);
	if (!outFile.is_open()) {
		buffer.abort();
		std::cerr << "Failed to open destination path \"" << dst.string() << "\"" << '\n';
		return;
	}

	std::vector<char> ch;
	std::streamsize chunk_sz;
	while (buffer.pop(ch, chunk_sz)) {
		//std::cout << "WRITE" << std::endl;
		//for (int i = 0; i < ch.size(); i++) {
		//	std::cout << ch[i];
		//}
		outFile.write(ch.data(), chunk_sz);
	}
}

std::optional<std::pair<fs::path, fs::path>> cli_options(int argc, char* argv[]) {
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
			return std::nullopt;
		}
		po::notify(vm);
	}
	catch (const po::error& e) {
		std::cerr << "Error: " << e.what() << '\n'
			<< "Usage: " << argv[0] << " [options] <source> <destination>\n"
			<< visible << '\n';
		return std::nullopt;
	}

	fs::path cwd = fs::current_path();
	fs::path src = cwd / vm["source"].as<std::string>();
	fs::path dst = cwd / vm["destination"].as<std::string>();

	if (!fs::exists(src)) {
		std::cerr << "Source path \"" << src.string() << "\" doesn't exist" << '\n';
		return std::nullopt;
	}

	if (!fs::is_regular_file(src)) {
		std::cerr << "Source path \"" << src.string() << "\" is not a regular file" << '\n';
		return std::nullopt;
	}

	if (fs::exists(dst)) {
		std::cerr << "Destination path \"" << dst.string() << "\" already exists" << '\n';
		return std::nullopt;
	}

	return std::pair{src, dst};
}

int copier(const fs::path& src, const fs::path& dst) {
	Queue<buffer_size> buffer;

	std::thread rthread(reader, std::ref(src), std::ref(buffer));
	std::thread wthread(writer, std::ref(dst), std::ref(buffer));
	wthread.join();
	rthread.join();
	
	if (buffer.isAborted()) return 1;
	return 0;
}


int main(int argc, char* argv[])
{
	auto paths = cli_options(argc, argv);

	if (paths == std::nullopt) return 1;
	auto& [src, dst] = paths.value();

	return copier(src, dst);
}
