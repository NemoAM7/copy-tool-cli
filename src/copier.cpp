#include "copier.h"
#include "bounded_queue.h"
#include "reader.h"
#include "writer.h"
#include <exception>
#include <functional>
#include <iostream>
#include <thread>

namespace copytool {

namespace {

// Prints the exception stored by a thread, if any. Rethrowing is the only way to inspect an
// exception_ptr.
void report_thread_error(const char* thread_name, const std::exception_ptr& error) {
	if (!error) return;

	try {
		std::rethrow_exception(error);
	}
	catch (const std::exception& e) {
		std::cerr << "Error in " << thread_name << " thread: " << e.what() << '\n';
	}
	catch (...) {
		std::cerr << "Unknown non-standard exception in " << thread_name << " thread" << '\n';
	}
}

} // namespace

CopyResult copier(const std::filesystem::path& src, const std::filesystem::path& dst) {
	ChunkQueue queue;

	std::exception_ptr reader_error = nullptr;
	std::exception_ptr writer_error = nullptr;

	std::thread reader_thread(reader, std::ref(src), std::ref(queue), std::ref(reader_error));
	std::thread writer_thread(writer, std::ref(dst), std::ref(queue), std::ref(writer_error));
	writer_thread.join();
	reader_thread.join();

	report_thread_error("reader", reader_error);
	report_thread_error("writer", writer_error);

	return queue.is_aborted() ? CopyResult::failure : CopyResult::success;
}

} // namespace copytool
