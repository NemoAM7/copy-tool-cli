#include "writer.h"
#include <string>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

void writer(const fs::path& dst, Queue<buffer_size>& buffer, std::exception_ptr& eptr) {
	try {
		std::ofstream outFile(dst, std::ios::binary);
		if (!outFile.is_open()) {
			buffer.abort();
			std::cerr << "Failed to open destination path \"" << dst.string() << "\"" << '\n';
			return;
		}

		//throw std::exception("out writer");

		std::vector<char> ch;
		std::streamsize chunk_sz = 0;
		while (buffer.pop(ch, chunk_sz)) {
			outFile.write(ch.data(), chunk_sz);

			//throw std::exception("in reader");

			if (outFile.fail()) {
				std::cerr << "Error while writing into the destination file.\n";
				buffer.abort();
				return;
			}
		}

		outFile.close();
		if (outFile.fail()) {
			std::cerr << "Error while closing the destination file.\n";
			buffer.abort();
		}
	}
	catch (...) {
		eptr = std::current_exception();
		buffer.abort();
	}	
}