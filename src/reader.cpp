#include "reader.h"
#include <fstream>
#include <iostream>
#include <vector>

namespace copytool {

void reader(const std::filesystem::path& src, ChunkQueue& queue, std::exception_ptr& error) {
	try {
		std::ifstream in_file(src, std::ios::binary);

		if (!in_file.is_open()) {
			queue.abort();
			std::cerr << "Failed to open source path \"" << src.string() << "\"" << '\n';
			return;
		}

		std::vector<char> chunk(chunk_size);
		std::streamsize bytes = 0;
		while (in_file.read(chunk.data(), chunk.size()) || in_file.gcount() > 0) {
			bytes = in_file.gcount();
			// push() fails only when the queue was aborted; whoever aborted it reported why.
			if (!queue.push(chunk, bytes)) return;
		}

		// read() sets failbit together with eofbit at a normal end of file, so only a failure
		// without eofbit, or badbit, is a real read error.
		if ((!in_file.eof() && in_file.fail()) || in_file.bad()) {
			std::cerr << "Error while trying to read from source." << '\n';
			queue.abort();
			return;
		}

		queue.finish();
	}
	catch (...) {
		error = std::current_exception();
		queue.abort();
	}
}

} // namespace copytool