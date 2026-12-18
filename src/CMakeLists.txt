# CMakeList.txt : CMake project for copy-tool-cli, include source and define
# project specific logic here.
#

add_executable (copy-tool-cli "main.cpp" "config.h" "options.h" "cli_options.cpp" "cli_options.h" "bounded_queue.h" "copier.cpp" "copier.h" "reader.cpp" "reader.h" "writer.cpp" "writer.h")

target_compile_features(copy-tool-cli PRIVATE cxx_std_20)
set_target_properties(copy-tool-cli PROPERTIES
	CXX_STANDARD_REQUIRED ON
	CXX_EXTENSIONS OFF
)

find_package(Boost REQUIRED COMPONENTS program_options)
target_link_libraries(copy-tool-cli PRIVATE Boost::program_options)

target_compile_options(copy-tool-cli PRIVATE
	$<$<CXX_COMPILER_ID:MSVC>:/WX;/W4>
	$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Werror>
)
