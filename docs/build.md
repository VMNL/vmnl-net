# Build

Run a preset of `CMakePresets.json` from the root of the repository with `cmake --workflow --preset <preset>`.

## Requirements

To build the library, you need CMake 3.28 or later (`cmake --version`) and one of these compilers:

- GCC 4.9 or later
- Clang 3.3 or later
- Apple Clang from Xcode 5.0 or later
- MSVC from Visual Studio 2022 version 17.9 or later, with the Windows SDK 10.0.22621.0 or later

> [!CAUTION]
> Their support is theoretical, as the CI only builds and tests with the compilers of the latest GitHub runners.

To test and check it, you also need:

- a C++17 compiler for the benchmarks
- Clang, as `clang` in the `PATH`, on Linux, for MemorySanitizer
- clang-format 23.1.4 for the formatting
- clang-tidy 23.1.4 and Ninja for the static analysis
- gcovr 8.6, with GCC or Clang, for the coverage
- Mull 0.39.1 and the Clang of LLVM 19, on Linux or macOS, for the mutation testing
- Doxygen 1.18 for the documentation

## Presets

| Preset | Usage | Platforms |
| --- | --- | --- |
| `release` | Builds the library in Release | All |
| `debug` | Builds the library in Debug | All |
| `test` | Builds and runs the tests, and builds the examples | All |
| `sanitize-address` | Runs the tests under AddressSanitizer and UndefinedBehaviorSanitizer | Linux, macOS |
| `sanitize-memory` | Runs the tests under MemorySanitizer | Linux |
| `coverage` | Measures the coverage of the tests, which must stay at 100% of lines and branches | Linux |
| `mutation` | Runs the mutants against the tests | Linux, macOS |
| `bench` | Builds the benchmarks | All |
| `docs` | Generates the documentation, and fails on any warning | All |
| `docs-internal` | Generates the documentation with the internal headers | All |
| `man` | Generates the man pages of the public API | All |
| `format` | Formats the sources | All |
| `format-check` | Checks the formatting | All |
| `tidy` | Checks the library with clang-tidy | All |

> [!NOTE]
> `man` is only a build preset, so run it with `cmake --preset docs` then `cmake --build --preset man`.

Each preset builds into `build/<preset>`, with the reports of `coverage` and `mutation` in `report/html`, the documentation in `docs/html`, and the examples and the benchmarks in `bin`.
`format` and `format-check` use `build/release`.
The man pages go to `build/docs/docs/man`, and `mutation` reads the Clang from `CC` and Mull's plugin from `MULL_PLUGIN`.
`cmake --list-presets=all` lists the presets with the names shown in the IDEs.

The presets read the environment variable `VMNL_NET_WARNINGS_AS_ERRORS` into the option of the same name, which turns the warnings of the library, the tests, the benchmarks and the examples into errors.
The CI sets it to `ON`, so a warning fails its build.
Set it to reproduce a CI failure locally, as in `VMNL_NET_WARNINGS_AS_ERRORS=ON cmake --workflow --preset test`.

## Options

Set these CMake options with `-D<option>=ON` or `OFF` when you configure the build.
"Main project" means `ON` when vmnl-net is built on its own, and `OFF` when a project adds it with `add_subdirectory()` or `FetchContent`.
The presets set them, and only `test` and the sanitizer presets build the examples.

| Option | Usage | Default |
| --- | --- | --- |
| `BUILD_SHARED_LIBS` | Builds a shared library instead of a static one | `OFF` |
| `VMNL_NET_BUILD_TESTS` | Builds the tests | Main project |
| `VMNL_NET_BUILD_EXAMPLES` | Builds the examples | Main project |
| `VMNL_NET_BUILD_BENCHMARKS` | Builds the benchmarks | `OFF` |
| `VMNL_NET_BUILD_DOCS` | Generates the documentation with Doxygen | `OFF` |
| `VMNL_NET_BUILD_DOCS_INTERNAL` | Adds the internal headers to the documentation | `OFF` |
| `VMNL_NET_INSTALL` | Generates the install rules | Main project |
| `VMNL_NET_WARNINGS_AS_ERRORS` | Treats the warnings as errors | `OFF` |
| `VMNL_NET_CLANG_TIDY` | Checks the library with clang-tidy | `OFF` |

## When something breaks

A failing function reports an error code, and `vmnl_net_error_as_string()` gives its message.

- A CI check fails. Run the preset of its job with `VMNL_NET_WARNINGS_AS_ERRORS=ON`, as above.
- The documentation fails on a link to a decision record. Doxygen leaves `docs/decisions` out, so link the record through its GitHub URL.
- clang-tidy misses the system headers on macOS. The `tidy` preset finds the SDK with `xcrun --show-sdk-path`, which needs the Xcode command line tools.
- The Benchmarks job fails. A benchmark stopped with an error, and the job log shows its message after `ERROR OCCURRED`.
- The Mutation job fails. A mutant survived on Linux or macOS, and the job summary lists it. Catch it with a test, or simplify the code when the mutant shows a part that serves nothing.
- A function reports `VMNL_NET_ENOMEM` or `VMNL_NET_ENOBUFS`. The [points of failure](architecture.md#points-of-failure) of the architecture say what the library does then.
