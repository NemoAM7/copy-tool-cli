#include "copier.h"
#include "reader.h"
#include "writer.h" 
#include <thread>
#include <functional>
namespace fs = std::filesystem;

int copier(const fs::path& src, const fs::path& dst) {
	Queue<buffer_size> buffer;

	std::thread rthread(reader, std::ref(src), std::ref(buffer));
	std::thread wthread(writer, std::ref(dst), std::ref(buffer));
	wthread.join();
	rthread.join();

	if (buffer.isAborted()) return 1;
	return 0;
}