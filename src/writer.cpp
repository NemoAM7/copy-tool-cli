#include "writer.h"
#include <string>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

void writer(const fs::path& dst, Queue<buffer_size>& buffer) {
	std::ofstream outFile(dst, std::ios::binary);
	if (!outFile.is_open()) {
		buffer.abort();
		std::cerr << "Failed to open destination path \"" << dst.string() << "\"" << '\n';
		return;
	}

	std::vector<char> ch;
	std::streamsize chunk_sz = 0;
	while (buffer.pop(ch, chunk_sz)) {
		//std::cout << "WRITE" << std::endl;
		//for (int i = 0; i < ch.size(); i++) {
		//	std::cout << ch[i];
		//}
		outFile.write(ch.data(), chunk_sz);
	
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