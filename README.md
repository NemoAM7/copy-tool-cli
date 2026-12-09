# copy-tool-cli

A small C++20 command-line file multithreaded copy tool.

## Requirements

- Windows, Visual Studio with the C++ workload (MSVC)
- CMake 3.20 or newer
- Ninja
- Conan 2

## Install (build)

1. Configure Conan once. In your default profile (`conan profile path default`) set:

   ```
   compiler.cppstd=20

   [conf]
   tools.cmake.cmaketoolchain:generator=Ninja
   tools.cmake.cmaketoolchain:user_presets=
   ```

2. Fetch dependencies (Boost.program_options). The first run compiles Boost and takes a while:

   ```
   conan install . --output-folder=out/conan/x64-debug --build=missing -s build_type=Debug
   ```

3. Configure and build from a Visual Studio developer prompt:

   ```
   cmake --preset x64-debug
   cmake --build out/build/x64-debug
   ```

   Or open the folder in Visual Studio, select **x64 Debug**, and build.

The executable is `out/build/x64-debug/copy-tool-cli/copy-tool-cli.exe`.

## Usage

```
copy-tool-cli [options] <source> <destination>
```

| Option | Meaning |
|---|---|
| `-h`, `--help` | Show help |

Relative paths are resolved from the current directory.

The tool refuses to run if the source does not exist, is not a regular file, or if the destination already exists.

Exit codes: `0` success, `1` error.

## Project layout

- `copy-tool-cli/copy-tool-cli.cpp`: entry point and argument handling
- `conanfile.txt`: dependencies (Boost, only `program_options` is built)
- `CMakePresets.json`: build presets
- `out/`: generated files, do not commit
