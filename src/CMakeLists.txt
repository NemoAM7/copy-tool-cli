# CMakeList.txt : CMake project for copy-tool-cli, include source and define
# project specific logic here.
#

# Add source to this project's executable.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON) 
set(CMAKE_CXX_EXTENSIONS OFF) 

add_executable (copy-tool-cli "main.cpp"  "config.h" "cli_options.cpp" "cli_options.h" "bounded_queue.h" "copier.h" "reader.h" "writer.h" "reader.cpp" "writer.cpp" "copier.cpp" "options.h")

find_package(Boost REQUIRED COMPONENTS program_options)
target_link_libraries(copy-tool-cli PRIVATE Boost::program_options)

target_compile_options(copy-tool-cli PRIVATE
	$<$<CXX_COMPILER_ID:MSVC>:/WX;/W4>
	$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Werror>
)


