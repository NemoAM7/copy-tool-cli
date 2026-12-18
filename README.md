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

- The reader thread reads one chunk at a time (1 MB, set by `chunk_size` in `src/config.h`) and pushes each chunk, with the number of valid bytes, into a queue of 4 slots (`buffer_size`). Both are compile-time constants.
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

The script uses the Release build (`out/build/x64-release`). Cases: 0 bytes, 1 byte, 1000 bytes, 32767, 32768 and 32769 bytes (around the original 32 KB chunk size), 131073 bytes, 7 MB and 700 MB. The cases around the current 1 MB chunk (1048575, 1048576, 1048577) are not in the script yet.

Not covered yet: failure-path cases (missing source, existing destination), a timeout for hangs, and unit tests for the queue.

## Benchmarking

`-b` copies the file twice: `std::filesystem::copy` writes `<destination>.std` and the tool writes `<destination>`, and each time is printed (the chunk size is printed to stderr). Delete both outputs before running again.

```
out\build\x64-release\src\copy-tool-cli.exe -b big.bin out1.bin
```

`tests/benchmark.ps1` does this on random data and repeats it. It builds one random source file in a temp folder, runs `-b` several times with fresh destinations, and cleans up:

```powershell
.\tests\benchmark.ps1 -Size 1GB -Count 5
```

`-Size` is the file size in bytes and `-Count` the number of runs. Use the Release build.

### Results

1 GB random file, Release build, 5 runs per row, median shown. Source and destination are on the same drive (the temp folder), queue depth 4. In every run `std::filesystem::copy` ran first.

| Chunk size | `std::filesystem::copy` | copy-tool-cli |
|---|---|---|
| 32 KB | 423 ms | 1135 ms |
| 1 MB | 519 ms | 1341 ms |
| 4 MB | 400 ms | 1153 ms |

The tool is about 2.6 to 2.9 times slower than `std::filesystem::copy`, and changing the chunk size from 32 KB to 4 MB did not change its time (the run-to-run ranges overlap). So the hand-off between the threads is not the bottleneck. A likely reason for the gap is that `std::filesystem::copy` on Windows copies inside the kernel, while this tool passes every byte through user memory and the C++ streams. That reason is untested: the next steps are to time a single-threaded read-and-write loop, a read-only pass and a write-only pass, and to try unbuffered streams.

The standard-library copy runs first in every run and leaves dirty pages behind, and its time varies a lot between runs (293 to 667 ms), so treat the ratio as approximate.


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
  benchmark.ps1         runs -b on a random file several times
conanfile.txt        dependencies (Boost, only program_options is built)
CMakePresets.json    build presets
out/                 generated files, do not commit
```
