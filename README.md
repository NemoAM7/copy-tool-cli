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

2. Open an **x64 Native Tools Command Prompt for VS** (check with `where cl.exe`: the first line must contain `Hostx64\x64`). A plain terminal or an x86 prompt picks the 32-bit compiler and the link fails.

3. Fetch dependencies (Boost.program_options). The first run compiles Boost and takes a while. Debug and Release each need their own install:

   ```
   conan install . --output-folder=out/conan/x64-debug --build=missing -s build_type=Debug
   conan install . --output-folder=out/conan/x64-release --build=missing -s build_type=Release
   ```

4. Configure and build. Use the preset that matches the Conan folder:

   ```
   cmake --preset x64-release
   cmake --build out/build/x64-release
   ```

   For a Debug build use `x64-debug` in both commands. In Visual Studio, open the folder, select **x64 Debug** or **x64 Release**, and build.

The executable is `out/build/<preset>/src/copy-tool-cli.exe`, for example `out/build/x64-release/src/copy-tool-cli.exe`.

If a build folder was configured in the wrong environment, delete it (`out/build/<preset>`) and configure again. CMake remembers the compiler it found.

## Usage

```
copy-tool-cli [options] <source> <destination>
```

| Option | Meaning |
|---|---|
| `-h`, `--help` | Show help |
| `-b`, `--benchmark` | Development option: also copy with `std::filesystem` and print both timings (see Benchmarking) |

Relative paths are resolved from the current directory.

The tool never overwrites: it refuses to run if the source does not exist, is not a regular file, or if the destination already exists.

Exit codes: `0` success, `1` error.

## How it works

- The reader thread reads up to 32 KB at a time and pushes each chunk, with the number of valid bytes, into a queue of 4 slots.
- The queue blocks the reader when it is full and the writer when it is empty (mutex and condition variable).
- When the reader reaches end of file it marks the queue finished; the writer drains what is left and stops.
- If either thread cannot open its file, hits a read or write error, or throws an exception, it aborts the queue so the other thread stops instead of waiting forever.
- An exception that escapes a `std::thread` would call `std::terminate`, so each thread catches everything, stores it as a `std::exception_ptr`, and aborts the queue. `copier` reports the stored exceptions after both threads are joined, and `main` has a final catch so nothing escapes as a crash.

## Testing

`tests/copy_acceptance.ps1` generates random files, copies each with the tool, and compares SHA-256 hashes of the source and the copy. It exits non-zero if any case fails.

Run it from the repo root after building:

```powershell
.\tests\copy_acceptance.ps1
.\tests\copy_acceptance.ps1 -FilePaths C:\path\to\your\file.bin   # also test your own files
```

The script uses the Release build (`out/build/x64-release`). Cases: 0 bytes, 1 byte, 1000 bytes, one byte either side of the chunk size (32767, 32768, 32769), 131073 bytes, 7 MB and 700 MB.

Not covered yet: failure-path cases (missing source, existing destination), a timeout for hangs, and unit tests for the queue.

## Benchmarking

`-b` copies the file twice: `std::filesystem` writes `<destination>.std` and the tool writes `<destination>`, and each time is printed. Delete both outputs before running again.

```
out\build\x64-release\src\copy-tool-cli.exe -b big.bin out1.bin
```

Use a Release build and a file of at least 0.5 GB. A single run is only a rough indication: the standard-library copy runs first and warms the OS file cache, and one sample is noisy. For conclusions, repeat several runs, alternate the order, and compare medians. Chunk size and queue depth (`src/config.h`) are the parameters to vary.

## Known limitations

- `--help` currently exits with code 1.
- A read that ends early without the stream reporting an error (a truncated read) is not detected; the byte count is not checked against the file size.
- A failed copy can leave a partial or empty destination file behind.
- Chunk size is 32 KB and the queue depth is 4; both are compile-time constants.
- Windows and MSVC only for now.
- `-b` runs both copies in one process and is not a rigorous benchmark.

## Project layout

```
src/
  main.cpp           entry point, top-level error handling, benchmark option
  cli_options.*      argument parsing and validation (the only place that uses Boost)
  options.h          parsed options (source, destination, benchmark flag)
  copier.*           starts the reader and writer threads, joins them, reports their exceptions
  reader.*           reader thread: source file -> queue
  writer.*           writer thread: queue -> destination file
  bounded_queue.h    blocking, thread-safe ring buffer (header-only template)
  config.h           chunk size and queue depth
tests/
  copy_acceptance.ps1   copies generated files and compares hashes
conanfile.txt        dependencies (Boost, only program_options is built)
CMakePresets.json    build presets
out/                 generated files, do not commit
```
