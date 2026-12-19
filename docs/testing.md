# Testing

## Tests

Tests use [utest.h](https://github.com/sheredom/utest.h), fetched by CMake.
A few stream tests keep a connection in progress by connecting to 192.0.2.1, an address of the documentation that no host owns.
They fail on a host without a route to it, or on a network that answers for it, as the connection then fails at once.

### Files

- one file per public function in `tests/api/`, named like its source, like `tests/api/buffer/buffer_prepare_tests.c`
- the behavior of a single buffer type in a folder of its own, like `tests/api/buffer/ring/buffer_ring_prepare_tests.c`
- the behavior that only one platform can trigger in a `posix/` or `win32/` folder, like `tests/api/socket/datagram/posix/socket_datagram_create_tests.c`
- the helpers of a module in `<module>_tests.h`, next to its tests, and every file listed in `tests/CMakeLists.txt`
- the containers, like the list, and the pure internal functions whose cases no public function can trigger, like the error translation, tested through their internal header in `tests/internal/`
- the other internal functions tested through the public ones
- a test of an internal function that is not inline only builds with the static library, as the shared one hides the internal symbols
- a system failure that no real run gives, tested in `tests/faults/` by making the call fail, on Linux with the static library only, as the [coverage exclusions](quality.md#coverage-exclusions) explain
- a number of system calls that only a wrapper sees, like the polls of a wait, counted in `tests/faults/` too
- a mutant that no test can catch on Linux or macOS, like a setting that both systems already apply, goes into `tools/equivalent_mutants.json` with its file, a part of its source line, its original code, its replacement and the reason, which the review checks, as [decision 0013](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0013-mutation-testing.md) explains
- no include of a C library header that `utest.h` already brings, like `<stdio.h>` or `<string.h>`

### Names

- the suite is the name of the function or the macro, with the type for the behavior of one type, like `vmnl_net_buffer_ring_prepare`
- the test says what the function does, as `<verb>_<object>_<condition>`, without articles or the words of the suite, the condition starting with `when`, `with`, `without` or `after`, like `prepares_two_views_when_free_space_wraps`
- the recurring cases keep the same name:

| Case | Name |
| --- | --- |
| Value returned | `returns_<value>`, like `returns_zero_when_empty` |
| Property kept | `keeps_<property>`, like `keeps_stored_bytes` |
| Documented no-op | `ignores_<argument>`, like `ignores_zero_bytes` |
| `VMNL_NET_EINVAL` | `rejects_<argument>`, like `rejects_zero_capacity` |
| `VMNL_NET_ENOTSUP` | `fails_as_unsupported` |
| `VMNL_NET_ENOBUFS` | `fails_when_full`, `fails_with_more_than_free_space` |
| `VMNL_NET_ENOMEM` | `fails_without_memory`, `fails_without_memory_for_<allocation>` |
| NULL error | `accepts_null_error` |

### Writing a test

- one behavior per test, with `ASSERT` to set the case up and `EXPECT` to check it
- a test checks the documented contract, not the implementation, so a behavior is documented before it is tested
- an exact error of the system checked only where every system version and network tested gives it, the success or the failure of the call otherwise, as [decision 0027](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0027-tests-of-answers-that-change.md) explains
- a test that fails on the runners only goes through a probe of the raw system calls before it changes
- each limit tested at its value and one past it
- from the nominal case to the limits, the errors and the nullable parameters, the NULL error last
- a `VmnlNetError` set to `UINT32_MAX` first, to prove the function writes it
- each test frees what it creates, and the `sanitize-address` preset checks it
- a test that replaces the allocator restores it before its first `ASSERT`, or leaves it to its fixture, whose teardown runs even after a failure
- a behavior shared by the types of a module is written once with `UTEST_I`, which runs it once per type, like the buffer types of `tests/api/buffer/buffer_tests.h`

```c
BUFFER_FIXTURE_I(vmnl_net_buffer_consume, types, 16)

UTEST_I(vmnl_net_buffer_consume, drops_first_bytes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(append(utest_fixture->buffer, "hello"));
    EXPECT_TRUE(vmnl_net_buffer_consume(utest_fixture->buffer, 2, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(data_equals(utest_fixture->buffer, "llo"));
}
```

## Benchmarks

Benchmarks use [Google Benchmark](https://github.com/google/benchmark), fetched by CMake when `VMNL_NET_BUILD_BENCHMARKS` is `ON`.
Each public function has its file, `bench/<module>/<name>_benchmarks.cpp`, listed in `bench/CMakeLists.txt`.
A benchmark is named `<function>/<case>`, like the suite and the condition of a test, with its function without `vmnl_net_` and its case when there are several, like `buffer_prepare/ring`.
It covers its sizes with `Range` or `Args`.
Compare a change with `tools/compare_benchmarks.sh <base>` on a quiet machine, after comparing a commit with itself to measure the noise of the day, as [decision 0004](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0004-benchmark-comparison-on-a-reference-machine.md) explains.
A gap within that noise is tolerated.
A larger gap after a code change is worth investigating, to see whether it is a real regression.
The CI only runs each benchmark once.
