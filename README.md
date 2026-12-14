# copy-tool-cli

A small C++20 command-line file copy tool. One thread reads the source file in chunks, a second thread writes them to the destination, and the two hand chunks to each other through a bounded, thread-safe queue.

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

The executable is `out/build/x64-debug/src/copy-tool-cli.exe`.

## Usage

```
copy-tool-cli [options] <source> <destination>
```

| Option | Meaning |
|---|---|
| `-h`, `--help` | Show help |

Relative paths are resolved from the current directory.

The tool never overwrites: it refuses to run if the source does not exist, is not a regular file, or if the destination already exists.

Exit codes: `0` success, `1` error.

## How it works

- The reader thread reads up to 32 KB at a time and pushes each chunk, with the number of valid bytes, into a queue of 4 slots.
- The queue blocks the reader when it is full and the writer when it is empty (mutex and condition variable).
- When the reader reaches end of file it marks the queue finished; the writer drains what is left and stops.
- If either thread cannot open its file, the queue is aborted and both threads stop.

## Testing

Copy a file, then compare hashes of the source and the copy. They must be identical:

```powershell
.\out\build\x64-debug\src\copy-tool-cli.exe src.bin dst.bin
(Get-FileHash src.bin).Hash -eq (Get-FileHash dst.bin).Hash
```

Sizes worth trying: 0 bytes, 1 byte, one byte either side of the chunk size (32767, 32768, 32769), and a large file.

## Known limitations

- `--help` currently exits with code 1.
- Read and write errors after the files are opened (for example a full disk) are not detected.
- A failed copy can leave an empty destination file behind.
- Chunk size is 32 KB and the queue depth is 4; both are compile-time constants.
- Windows and MSVC only for now.

## Project layout

```
src/
  main.cpp           entry point
  cli_options.*      argument parsing and validation (the only place that uses Boost)
  copier.*           starts the reader and writer threads and joins them
  reader.*           reader thread: source file -> queue
  writer.*           writer thread: queue -> destination file
  bounded_queue.h    blocking, thread-safe ring buffer (header-only template)
  config.h           chunk size and queue depth
conanfile.txt        dependencies (Boost, only program_options is built)
CMakePresets.json    build presets
out/                 generated files, do not commit
```
