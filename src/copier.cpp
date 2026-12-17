#include "copier.h"
#include "reader.h"
#include "writer.h" 
#include <thread>
#include<iostream>
#include <functional>
namespace fs = std::filesystem;

void eptrHelper(std::exception_ptr& eptr) {
	if (eptr) {
		try {
			std::rethrow_exception(eptr);
		}
		catch (const std::exception& e) {
			std::cerr << "Error occured in subthread: " << e.what() << "\n";
		}
		catch (...) {
			std::cerr << "Unknown non-standard exception caught!\n";
		}
	}
}

int copier(const fs::path& src, const fs::path& dst) {
	Queue<buffer_size> buffer;

	std::exception_ptr r_eptr = nullptr;
	std::exception_ptr w_eptr = nullptr;

	std::thread rthread(reader, std::ref(src), std::ref(buffer), std::ref(r_eptr));
	std::thread wthread(writer, std::ref(dst), std::ref(buffer), std::ref(w_eptr));
	wthread.join();
	rthread.join();

	eptrHelper(r_eptr);
	eptrHelper(w_eptr);

	if (buffer.isAborted()) return 1;
	return 0;
}