#include "reader.h"
#include <string>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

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
		if (!buffer.push(ch, chunk_sz)) break;
	}
	buffer.finish();
}