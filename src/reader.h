#pragma once
#include "bounded_queue.h"
#include "config.h"
#include <filesystem>


void reader(const std::filesystem::path& src, Queue<buffer_size>& buffer, std::exception_ptr& eptr);
