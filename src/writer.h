
#pragma once
#include "bounded_queue.h"
#include "config.h"
#include <filesystem>


void writer(const std::filesystem::path& dst, Queue<buffer_size>& buffer, std::exception_ptr& eptr);
