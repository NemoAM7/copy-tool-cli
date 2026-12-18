#include "writer.h"
#include <fstream>
#include <iostream>
#include <vector>

namespace copytool {

void writer(const std::filesystem::path& dst, ChunkQueue& queue, std::exception_ptr& error) {
	try {
		std::ofstream out_file(dst, std::ios::binary);
		if (!out_file.is_open()) {
			queue.abort();
			std::cerr << "Failed to open destination path \"" << dst.string() << "\"" << '\n';
			return;
		}

		std::vector<char> chunk;
		std::streamsize bytes = 0;
		while (queue.pop(chunk, bytes)) {
			out_file.write(chunk.data(), bytes);

			if (out_file.fail()) {
				std::cerr << "Error while writing into the destination file." << '\n';
				queue.abort();
				return;
			}
		}

		// Buffered data is flushed on close, so a failure can show up only here.
		out_file.close();
		if (out_file.fail()) {
			std::cerr << "Error while closing the destination file." << '\n';
			queue.abort();
		}
	}
	catch (...) {
		error = std::current_exception();
		queue.abort();
	}
}

} // namespace copytool
