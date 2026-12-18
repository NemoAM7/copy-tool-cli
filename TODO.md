# TODO

Working list for copy-tool-cli. Tick items as you finish them. Order inside each section is rough priority.

## Mentor's four points

- [x] 1. Empty, small and huge files, compared byte for byte (`tests/copy_acceptance.ps1`: 0, 1, 1000, chunk boundaries, 700 MB, SHA-256)
- [x] 2. `reader.cpp`: separate end of file from read error
- [ ] 3. Exception handling in `std::thread`
  - [x] Catch in each thread, store `std::exception_ptr`, `abort()` the queue, report after `join()`
  - [ ] Throw-injection test: `throw` at the start and in the middle of the reader and of the writer, and one non-`std::exception` throw (`throw 42;`). Each must exit non-zero, print a message, and not hang. Remove the throws afterwards.
- [ ] 4. Measure copy time for a huge file and compare with `std::filesystem::copy`
  - [ ] `tests/benchmark.ps1` that is a real benchmark (see "Benchmark script" below)
  - [ ] Release build, file of at least 0.5 GB
  - [ ] Vary chunk size (32 KB, 256 KB, 1 MB, 4 MB) and queue depth (2, 4, 8) in `src/config.h`; rebuild between runs
  - [ ] Results table in the README (machine, drive, warm or cold cache)
  - [ ] Write the conclusion. If `fs::copy` still wins, explain why (OS-level copy routine).

## Benchmark script (`tests/benchmark.ps1`)

- [ ] Parameters: file size (default about 1024 MB) and number of runs (5 to 10)
- [ ] One large source file only; write random bytes in blocks through a `FileStream`, not a 700 MB array
- [ ] One warm-up run, thrown away
- [ ] Fresh destination names every run (`-b` fails if `<dest>` or `<dest>.std` exists), or delete them between runs
- [ ] Capture `-b` output and parse the two `Elapsed time` lines
- [ ] Alternate which copy runs first (`-b` always runs `fs::copy` first, which warms the cache for the tool)
- [ ] Print min, median and max for each variant, plus MB/s
- [ ] Remove the unused small test cases (`small2` to `small6`) and clean up temp files in `finally`
- [ ] Decide how to vary chunk size and queue depth (rebuild per config, or make them run-time options)

## Correctness and robustness

- [ ] Byte-count check in the reader against `file_size(src)`, to catch truncated reads that look like a clean end of file
- [ ] Fix `--help` so it exits 0 (return a three-outcome result instead of `optional`)
- [ ] Ask mentor: what happens to a partial destination file after a failure?
- [ ] Fix `Queue<capacity>`: storage uses the global `buffer_size`, not `capacity`
- [ ] Test the write-failure path once (small RAM disk or an almost full drive)

## Acceptance tests (`tests/copy_acceptance.ps1`)

- [ ] Failure-path cases that must exit non-zero: missing source, existing destination, directory as source, missing destination folder
- [ ] Timeout, so a hang shows as FAIL instead of freezing the script
- [ ] Repeat loop (20 or more runs of a mid-size file) to catch rare races
- [ ] Mutation check: break the writer on purpose (for example comment out `outFile.write`) and confirm the script reports FAIL
- [ ] Rename `small2` to `small6` to say what they test (chunk boundaries); make the 700 MB case optional
- [x] Delete `tests/abcd.txt` (empty stray file)
- [ ] Later: unit tests for `Queue` (Catch2 or GoogleTest via Conan) registered with `ctest`

## Code quality

- [x] Put the code in a namespace (`copytool`); use one naming style (snake_case functions and variables, trailing `_` on all private members)
- [x] `using ChunkQueue = Queue<buffer_size>;` so `reader` and `writer` stop repeating the type
- [x] `copier` returns a result (`CopyResult`) and `main` maps it to the exit code
- [x] One-line contract comments on public functions (what `push` and `pop` return, which calls block)
- [x] `eptrHelper` in `copier.cpp`: now `report_thread_error` in an anonymous namespace, typo fixed, says which thread failed
- [x] Tidy `cli_options.h` (unused `<utility>`), stray blank lines, include spacing
- [x] `target_compile_features(copy-tool-cli PRIVATE cxx_std_20)` instead of the global `set()` calls
- [x] Root `CMakeLists.txt`: test only `$<CXX_COMPILER_ID:MSVC>` so Hot Reload works again with `LANGUAGES CXX`
- [ ] Consider moving the `-b` benchmark out of `main.cpp`

## Housekeeping

- [x] `.gitignore`: add `*.bin` and `*.std` (the existing `[Bb]in/` only matches folders)
- [ ] Do not create test files in the repo root; use the temp folder or `out/`
- [ ] Keep the README in step with the tests list and benchmark results
- [ ] Small commits with messages that say what changed and why
- [ ] Make presets less machine-specific (no hard-coded `cl.exe`) if someone else needs to build it

## Questions for the mentor

- [ ] What should happen to a partial destination file on failure?
- [ ] Is Windows-only acceptable?
- [ ] Is there a throughput target or a preferred chunk size?
- [ ] Should `-b` stay in the tool, or should the benchmark live separately?

## Build reminders

- Use an **x64 Native Tools Command Prompt for VS**; check `where cl.exe` shows `Hostx64\x64`.
- Release: `conan install . --output-folder=out/conan/x64-release --build=missing -s build_type=Release`, then `cmake --preset x64-release`, then `cmake --build out/build/x64-release`.
- If a build folder was configured in the wrong environment, delete `out/build/<preset>` and configure again.
