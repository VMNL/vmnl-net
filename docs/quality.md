# Quality

Every pull request is built and tested on Windows, macOS and Linux, each on x86-64 and arm64.
It must also pass the formatting, the static analysis, the sanitizers, a coverage of 100%, the mutation testing, a run of each benchmark and a documentation without warnings, and its commit messages must follow the conventions.
The ruleset of `main` requires each of these jobs, so a failure blocks the merge.
A tag that matches the version of the project builds the release for the same six platforms and publishes it.

## Tools

- clang-format checks the formatting, with the `format-check` preset.
- clang-tidy checks the library with the `tidy` preset, on Linux for its `posix` code and on Windows for its `win32` code. The code that only macOS builds, like `posix/socket_system_non_blocking.c`, stays out of the CI, so a local run of the preset on macOS checks it.
- The compilers treat warnings as errors in the CI, through `VMNL_NET_WARNINGS_AS_ERRORS`.
- AddressSanitizer, UndefinedBehaviorSanitizer and MemorySanitizer run the tests.
- gcovr fails below 100% of the lines and branches covered by the tests. A system failure that no real run gives, like setsockopt() on a socket just opened, comes from a test that makes the call fail, as [Coverage exclusions](#coverage-exclusions) explains.
- Mull fails while a mutant survives on both Linux and macOS, except on a line that no test runs, as [decision 0013](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0013-mutation-testing.md) explains.
- Doxygen fails on any documentation warning, like an undocumented function.
- The benchmarks build and run once.

## Workflows

The workflows live in `.github/workflows` and pin the versions of their tools at the top.
Each job runs a preset of [build.md](build.md), so a failure can be reproduced locally.

| Workflow | Trigger | Role |
| --- | --- | --- |
| `ci.yml` | Pull requests, pushes to `main`, manual runs | Runs the tools above |
| `conventions.yml` | Pull requests, when opened, edited or updated | Checks the title and the commit messages |
| `documentation.yml` | Pull requests, pushes to `main`, manual runs | Generates the reference and the man pages, and deploys the reference to GitHub Pages from `main` only |
| `release.yml` | Tags starting with `v` | Builds and publishes a release |

### CI

| Job | Runners | Preset |
| --- | --- | --- |
| Lint | Ubuntu | `format-check` |
| Tidy | Windows, Ubuntu | `tidy` |
| Coverage | Ubuntu | `coverage` |
| Mutation | Ubuntu 24.04, macOS 26 | `mutation` |
| Test | Windows, macOS and Linux, each on x86-64 and arm64 | `test` |
| Benchmarks | Ubuntu | `bench` |
| Sanitize | Ubuntu, with Clang | `sanitize-address`, `sanitize-memory` |

The tests build a static and a shared library on each runner, then install it, which checks the install rules.
The coverage writes its summary into the run and uploads its HTML report.
The benchmarks run once each, and fail if one reports an error.
A new push cancels the run still going on the same branch.

### Mutations

Mull and LLVM 19 run the mutants on Ubuntu 24.04 and on macOS 26, and each system uploads its report.
A last job merges both reports with `tools/merge_mutants.jq`, where a mutant counts as caught if one system caught it.
It writes the summary into the run, uploads the merged report, then checks it with `tools/check_mutants.jq`.
The check fails unless each mutant is caught, sits on a line that no test runs, or is listed in `tools/equivalent_mutants.json`.

### Release

A tag like `v0.3.0` starts the release.

1. The first job checks that the tag matches the version of the CMake project.
2. Doxygen generates the man pages.
3. The `release` preset builds a static and a shared library on the six runners of the tests. Each build goes into `vmnl_net-<tag>-<platform>-<type>.tar.gz`, with the license, the README and, outside Windows, the man pages.
4. The last job publishes the twelve archives as a GitHub release, with generated notes.

### Conventions

The job fetches `tools/commit_message.py` from vmnl-graphics, then checks the title of the pull request and each of its commits, except the merge commits.
It skips the pull requests of Dependabot.

### Dependabot

The workflows pin each action by its commit, with its version in a comment.
Dependabot looks for new versions every Monday and ignores those younger than 7 days.
It groups the updates in one pull request, with the `cicd` prefix and the `area:ci` label.

## Changes stopped by the CI

### Warnings on other compilers

> November 20, 2026

[#79](https://github.com/VMNL/vmnl-net/pull/79) turned the warnings into errors in the CI.
It built and passed the tests on macOS with AppleClang, but the other compilers found three warnings.

- GCC reported `resizable_types` as unused, a static table of `tests/buffer/buffer_tests.h` (now in `tests/api/buffer/`) that `buffer_create_tests.c` does not use. [d3afd77](https://github.com/VMNL/vmnl-net/commit/d3afd77) made the type tables `const`.
- MSVC reported C4232 on the addresses of `malloc()`, `realloc()` and `free()`, imported from the DLL of the C runtime, in the default allocator of `src/allocator/allocator_set.c`. [f723f19](https://github.com/VMNL/vmnl-net/commit/f723f19) points it to static wrappers.
- MSVC reported C4013 on `Sleep()`, called without a declaration in `tests/clock/clock_now_tests.c`, now in `tests/api/clock/`. [7e46881](https://github.com/VMNL/vmnl-net/commit/7e46881) includes `windows.h`, or `unistd.h` elsewhere, before `utest.h`.

On 6767596, 9 jobs of the run [44770063780](https://github.com/VMNL/vmnl-net/actions/runs/44770063780) failed.
On f723f19, the 4 Windows test jobs of [44772292657](https://github.com/VMNL/vmnl-net/actions/runs/44772292657) still failed.
On 7e46881, [44777241805](https://github.com/VMNL/vmnl-net/actions/runs/44777241805) passed.
The ruleset of `main` then required every test job and the coverage job, so the pull request stayed blocked until the last run passed.

### Views split on Windows

> November 26, 2026

[#109](https://github.com/VMNL/vmnl-net/pull/109) gave the buffer views the layout of the system buffers, so a span larger than a view takes several views on Windows.
The CI stopped it on three points.

- The Windows tests saw `vmnl_net_buffer_prepare()` fail with `VMNL_NET_EINVAL` instead of `VMNL_NET_ENOMEM` for `SIZE_MAX` bytes. The dynamic buffer counted the views before checking the overflow, and `SIZE_MAX` bytes take more views than the caller gave on Windows. [aca5b18](https://github.com/VMNL/vmnl-net/commit/aca5b18) checks the overflow first, like the ring and chunked buffers.
- clang-tidy reported two adjacent `size_t` parameters easily swapped in the ring buffer, the glibc headers of `iovec` and `ssize_t` that no source included, and the cast of a `SOCKET` to a `HANDLE`. [802988a](https://github.com/VMNL/vmnl-net/commit/802988a) computes the ring buffer's two spans in one helper, [beb4b46](https://github.com/VMNL/vmnl-net/commit/beb4b46) makes `misc-include-cleaner` report only unused includes, and [b1a970d](https://github.com/VMNL/vmnl-net/commit/b1a970d) covers the cast that `SetHandleInformation()` requires with a `NOLINT`.
- Mull found 11 mutants alive in the ring buffer's split code, which only splits on Windows, where Mull does not run. [802988a](https://github.com/VMNL/vmnl-net/commit/802988a) adds two helpers that describe and count two spans with the limit as a parameter, and their tests split bytes on every system.

## Baseline

> November 21, 2026

clang-tidy entered the CI with [#86](https://github.com/VMNL/vmnl-net/pull/86).
The current `.clang-tidy`, run on `main` just before it ([b96de83](https://github.com/VMNL/vmnl-net/commit/b96de83)) on macOS, reports 39 warnings in the library.

- 35 `misc-include-cleaner`, for headers used without being included directly
- 2 `readability-magic-numbers` and 1 `bugprone-signed-bitwise`, in `src/version/version.c`
- 1 `readability-math-missing-parentheses`, in `src/context/context_advance.c`

[#86](https://github.com/VMNL/vmnl-net/pull/86) fixed all of them, and each source then included the headers it used.
Since then the count stays at 0, as the CI runs clang-tidy with `--warnings-as-errors`.

## Final measurement

> May 2027

The same command runs at the end of the year, and its result comes here.

## Rules

The checks of the `bugprone`, `cert`, `clang-analyzer`, `misc`, `performance`, `portability` and `readability` families are on, and the naming options follow the [conventions](conventions.md).
Five custom checks cover the conventions that no check covers.

- `explicit-comparison` flags a condition that is not a comparison, like `if (ready)` or `if (!pointer)`, and asks to compare it with `== true`, `== false`, `== NULL` or `!= NULL`.
- `conversion-to-bool` asks to compare a value instead of converting it to a bool.
- `sizeof-expression` asks for `sizeof` without parentheses on an expression.
- `ternary-condition` asks for the condition of a ternary in parentheses.
- `const-value` keeps `const` for what a pointer points to and for static tables.

Three checks are off.

- `clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling` flags `memcpy()` or `memmove()` and asks for their bounds-checked versions, like `memcpy_s()`. These come from Annex K of C11, an optional part of the standard. glibc never provided it, as WG14 noted in [N1967](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1967.htm), and macOS only provides `memset_s()`, so the library cannot call them on Linux and macOS.
- `readability-implicit-bool-conversion` flags every comparison the conventions ask for. In C, `true` and `false` are integers, so `vmnl_net_buffer_is_empty(buffer) == false` converts the bool to an integer, and the check has no option to ignore it. `conversion-to-bool` keeps its useful part, the real conversions like `bool set = pointer;`.
- `readability-trivial-switch` asks to write a `switch` with few cases as an `if`/`else`. The library keeps a `switch` when it reads better, like the one on the result of `inet_pton()` in `vmnl_net_address_make()`.

`misc-include-cleaner` only reports the includes that a source does not use.
A missing include breaks the build on the system that lacks it, and the CI builds on Linux, macOS and Windows.
It ignores the headers of the Windows SDK, which a source reaches through `windows.h` or `winsock2.h`, as Microsoft documents.

`readability-magic-numbers` ignores the powers of 2, like the 16 bytes of an IPv6 address in `VmnlNetAddress`, which a named constant would only repeat.

clang-tidy only checks the library.
On November 22, 2026, the same configuration reported 737 distinct warnings in the tests, 383 in the benchmarks and 19 in the examples, and almost all of them were noise.
The utest.h macros inflate the cognitive complexity and the magic numbers of the tests, the benchmarks are C++ while the configuration targets C, and the examples print with `printf()` without checking its result.

## Coverage exclusions

A line stays out of the coverage only when no test can reach it, and its exclusion then gives its reason in a comment of the code, like `/* GCOVR_EXCL_BR_LINE: ... */`.
The coverage runs on Linux, where the tests make the system calls fail that no real run fails, like setsockopt() on a socket just opened or poll().
The linker sends the calls of setsockopt(), getsockopt(), getsockname(), getpeername(), listen(), poll(), shutdown() and sendmsg() to the wrappers of `tests/faults/socket_system_faults.c`, through its `--wrap` option.
Each wrapper counts its calls, fails once when a test arms it, and calls the system otherwise.
Only the static library takes them, as a shared library calls the system itself.
A wrapper reaches the system through the usual symbol, so the sanitizers still intercept the call, and MemorySanitizer passes with them.

## Technical debt

### Sorted list of timers

> Since October 12, 2026

- Why it stays: the naive list came first, as [decision 0011](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0011-sorted-list-of-timers.md) explains, and [#100](https://github.com/VMNL/vmnl-net/issues/100) compares a wheel and a heap in 0.5.0 for [decision 0012](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0012-timer-structure.md)
- What it costs: a start walks the list with deadlines out of order, which [decision 0011](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0011-sorted-list-of-timers.md) measures with 32,000 active timers
- What fixing it would cost: to be estimated

### One allocation per object

> Since October 21, 2026

- Why it stays: [decision 0008](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0008-opaque-handles.md) keeps opaque handles, and pools owned by the context only come once the benchmarks show the need
- What it costs: each buffer and timer is a call to the allocator, which the `buffer_create` and `timer_create` benchmarks measure
- What fixing it would cost: to be estimated
