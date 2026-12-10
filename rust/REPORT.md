# Rust integration report

Implementation date: 2026-11-13.
Initial commit: `04772cacf57e945cfe8449c961ed1228dbef4b08`.
Working branch: `feature/rust-bindings`.
The initial worktree was clean; no pre-existing user modifications were present.

## Delivered architecture

The repository-root Cargo workspace contains a root `vmnl-net-sys` package and `rust/vmnl-net`.
The root sys manifest intentionally packages the existing C tree in place, so no native source/header copy, move or change is necessary.
Its Rust implementation lives under `rust/vmnl-net-sys`.
The wrapper and its native dependency build from isolated published archives with no parent-checkout path.
CMake owns native compilation, static linking configuration, platform selection and generated export headers inside `OUT_DIR`.
Versioned bindgen output needs no libclang during normal builds.
The explicit generator and CI compare public signatures, constants and layouts.

## Public native coverage

All 31 implemented public functions are exposed in `vmnl-net-sys`.
Each signature is checked by a Rust function-pointer type assertion.
The safe wrapper supplies ownership-aware equivalents; allocator replacement and uninitialized-byte commit retain explicit unsafe contracts.

| Module | Count | Functions |
| --- | ---: | --- |
| version | 2 | `vmnl_net_version`, `vmnl_net_version_string` |
| error | 1 | `vmnl_net_error_as_string` |
| clock | 2 | `vmnl_net_clock_now`, `vmnl_net_clock_elapsed` |
| allocator | 1 | `vmnl_net_allocator_set` |
| buffer | 12 | `vmnl_net_buffer_create`, `vmnl_net_buffer_size`, `vmnl_net_buffer_capacity`, `vmnl_net_buffer_is_empty`, `vmnl_net_buffer_clear`, `vmnl_net_buffer_resize`, `vmnl_net_buffer_shrink`, `vmnl_net_buffer_prepare`, `vmnl_net_buffer_commit`, `vmnl_net_buffer_data`, `vmnl_net_buffer_consume`, `vmnl_net_buffer_destroy` |
| context | 4 | `vmnl_net_context_create`, `vmnl_net_context_remaining`, `vmnl_net_context_advance`, `vmnl_net_context_destroy` |
| timer | 9 | `vmnl_net_timer_create`, `vmnl_net_timer_is_active`, `vmnl_net_timer_interval`, `vmnl_net_timer_remaining`, `vmnl_net_timer_set_callback`, `vmnl_net_timer_set_interval`, `vmnl_net_timer_start`, `vmnl_net_timer_stop`, `vmnl_net_timer_destroy` |

## Safe abstractions

`Error(u32)` preserves unknown codes and implements standard error formatting.
`Version` provides const component extraction and static borrowed native text.
`Timestamp` keeps absolute native readings distinct from checked `Duration` conversions.
`allocator::set` requires global exclusive access, no live native objects and compatible non-unwinding callbacks.
`Buffer` selects flat, ring, dynamic or chunked storage without exposing native layouts.
`Data` lends initialized slices and `Prepared` lends exact uninitialized reservations through `MaybeUninit<u8>`.
`append` initializes and commits internally; advanced commit requires an explicit initialization proof from its caller.
Geometrically collected descriptors avoid repeated per-chunk prefix searches.
`Context` owns timers and callbacks; IDs include a nonwrapping context identity, slot and generation.
A free-slot chain avoids a linear registry search for every timer creation.
`TimerControl` cannot destroy or recursively advance its context.
Native cancellation is immediate, while executing, removed and replaced callback state stays alive until native dispatch has returned.
Unwinding callback panics are caught and resumed only in Rust; aborting panics remain fatal.
Owning types deliberately implement neither Send nor Sync.

## Native limitations and mitigations

The static audit of dynamic growth at `src/buffer/dynamic/buffer_dynamic_prepare.c:8` identified a potentially out-of-range double-to-size_t conversion.
The static audit of chunked growth at `src/buffer/chunked/buffer_chunked_resize.c:11`, `:21` and `:23` identified unchecked capacity additions and chunk rounding near SIZE_MAX.
These findings were not reproduced with deliberately invalid native state and were not fixed in C.
The safe wrapper bounds requested capacities and resulting lengths to `isize::MAX / 2`, leaving room for the bundled growth rules and valid Rust slices.
Raw bindings retain the native caller obligations.

Destroying a native context during periodic dispatch can leave native reinsertion using freed context memory (`src/context/context_advance.c:25–34`).
The safe wrapper keeps its context exclusively borrowed and live until dispatch returns and exposes only limited callback control.
Cross-context timer transfer remains a raw-only operation.
Registered callback capture destruction is deferred until C returns, which is a documented Rust ownership policy.
User callbacks require owned static captures.
No GlobalAlloc adapter or system-library mode is implemented.
Rust metadata allocations use Rust's allocator, independently of native allocator replacement.
The native clock's platform assumptions are inherited unchanged.
See `rust/vmnl-net/docs/safety.md` for the detailed reasoning.

## Validation performed

Executed on Linux x86_64 with GCC 13.2.1, Clang 16.0.6, CMake 3.31.10 and Rust 1.93.1.
The Rust workspace also passed on its declared minimum Rust 1.85.0.

| Check | Result |
| --- | --- |
| Native C regression suite | 482 passed, 0 failed |
| Rust unit tests | 2 passed |
| Rust integration tests | 24 passed |
| Rust ABI tests | 3 passed, covering all 31 signatures |
| Executable documentation examples | 2 passed |
| Borrowing/unsafe/Send/Sync compile-fail tests | 9 passed |
| Native C instrumented with ASan and UBSan, exercised by Rust tests | Passed, including doctests |
| Versioned binding regeneration check | Passed with libclang 16 and libclang 18.1.1 |
| Rustfmt | Passed |
| Clippy, all workspace targets/features, warnings denied | Passed |
| Rustdoc, warnings denied | Passed |
| Isolated sys and wrapper archives | Built and tested outside the checkout |
| CMake 3.27.7 rejection | Expected failure with explicit minimum-version diagnostic |

The ASan/UBSan checks required execution outside the sandbox because LeakSanitizer cannot run under the sandbox's ptrace restrictions.
Rustdoc received the same sanitizer linker options as normal tests so native instrumentation was linked correctly.
The C source/header contents were unchanged for these runs.

The local traversal benchmark includes descriptor acquisition and visits all chunk views without reading/copying the payload.
For 1, 2, 4, 8 and 16 MiB, measured mean traversal times over 1000 iterations were approximately 0.488, 1.071, 2.123, 4.792 and 10.688 microseconds.
These host-specific measurements are consistent with the geometric/linear traversal strategy; they are not a portable performance guarantee.

## Commands

```sh
cargo build --workspace --locked
cargo test --workspace --locked
cargo +1.85.0 test --workspace --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo doc --workspace --no-deps --locked
cargo run -p vmnl-net-sys --features generate-bindings --bin generate-bindings --locked -- --check
cargo bench -p vmnl-net --bench chunked_traversal
python rust/tools/verify_packages.py
```

Set CMAKE to an executable >= 3.28 when necessary.
The validation machine used `/tmp/vmnl-rust-tools/cmake/data/bin/cmake`; no delivered file depends on that path.

```sh
CC=clang \
CFLAGS='-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer' \
RUSTFLAGS='-C linker=clang -C link-arg=-fsanitize=address -C link-arg=-fsanitize=undefined' \
RUSTDOCFLAGS='-C linker=clang -C link-arg=-fsanitize=address -C link-arg=-fsanitize=undefined' \
CARGO_TARGET_DIR=/tmp/vmnl-rust-sanitize cargo test --workspace --locked
```

## Platform verification and remaining work

Linux x86_64 is actually verified locally, including GCC native regression tests, Clang native sanitizers and both Rust versions.
Windows and macOS execution has not occurred in this local environment.
The new CI workflow covers Linux, Windows and macOS on x86_64/aarch64, plus MSRV and native sanitizer checks; those remote jobs still need to run.
Bindings, runtime behavior and ABI are checked on each configured native target, with matching Rust and Python/libclang architectures.
No claim is made that unexecuted remote jobs passed.

Cargo 1.93.1 encountered an internal temporary-registry checksum error when verifying both unpublished packages directly as one workspace.
The delivered verification script creates both archives and then builds/tests their extracted contents with a local patch to the extracted sys crate.
This validates packaging without depending on the checkout and without uploading anything.
For an actual release, publish the sys crate first, then the safe crate after its dependency is available in the registry.
No package, commit or branch was pushed or published by this task.

## Initial implementation files (2026-11-13)

Modified: `.gitignore` adds only the Rust target directory exclusion.
Created files:

- `.github/workflows/rust.yml`
- `Cargo.lock`
- `Cargo.toml`
- `rust/README.md`
- `rust/REPORT.md`
- `rust/tools/verify_packages.py`
- `rust/vmnl-net-sys/README.md`
- `rust/vmnl-net-sys/bindings/bindings.rs`
- `rust/vmnl-net-sys/build.rs`
- `rust/vmnl-net-sys/src/lib.rs`
- `rust/vmnl-net-sys/tests/abi.rs`
- `rust/vmnl-net-sys/tools/generate_bindings.rs`
- `rust/vmnl-net/Cargo.toml`
- `rust/vmnl-net/README.md`
- `rust/vmnl-net/SAFETY.md`
- `rust/vmnl-net/benches/chunked_traversal.rs`
- `rust/vmnl-net/src/allocator.rs`
- `rust/vmnl-net/src/buffer/mod.rs`
- `rust/vmnl-net/src/context/mod.rs`
- `rust/vmnl-net/src/context/timer.rs`
- `rust/vmnl-net/src/error.rs`
- `rust/vmnl-net/src/lib.rs`
- `rust/vmnl-net/src/time.rs`
- `rust/vmnl-net/src/version.rs`
- `rust/vmnl-net/tests/allocator.rs`
- `rust/vmnl-net/tests/buffers.rs`
- `rust/vmnl-net/tests/foundations.rs`
- `rust/vmnl-net/tests/timers.rs`

## Vérification de l’intégrité des sources C

The initial snapshot protected 159 tracked files: 133 `.c`, 17 `.h`, 9 `.cpp`, and 0 `.hpp`.
Each file was compared byte-for-byte through a SHA-256 digest against its saved initial contents.
Git's native-extension diff against the initial commit is empty.
No native file was restored, reformatted, renamed, moved or removed.
No new native source/header exists among nonignored project files; generated native build/install artifacts are confined to build output directories.

| Category | Modified | Deleted or renamed |
| --- | ---: | ---: |
| .c | 0 | 0 |
| .h | 0 | 0 |
| .cpp | 0 | 0 |
| .hpp | 0 | 0 |

```sh
git diff --name-status 04772cacf57e945cfe8449c961ed1228dbef4b08 -- '*.c' '*.h' '*.cpp' '*.hpp'
git ls-files --others --exclude-standard -- '*.c' '*.h' '*.cpp' '*.hpp'
```

Both commands produced no native file changes or additions during final verification.

## Graphics-standard review (2026-11-23)

This follow-up applies the conventions documented in `../vmnl/AGENTS.md`,
`../vmnl/docs/RUST.md`, `../vmnl/CONTRIBUTING.md` and demonstrated by
`../vmnl/crates/vmnl_graphics/`. The earlier sections record the initial
implementation and its historical measurements; the evidence below is specific
to this review.

### Result

- Shared Cargo metadata, Rust 2021 edition and the graphics workspace's Rust,
  Rustdoc and Clippy lint policy. The existing Rust 1.85 minimum is retained.
- A crate-root facade exposing `Context`, timer types, `Timestamp`, `Version`,
  `Error`, buffer types and `VMNLResult<T>`. Context, error, time and version
  implementation modules are now private; client imports use the facade.
- Focused modules for buffer data, prepared storage, native timer registration,
  callback dispatch and internal tests. Ownership and native timer semantics are
  preserved.
- SPDX headers, documented unsafe invariants, explicit error and allocation
  contracts, checked conversions and appropriate `must_use`/inline annotations.
  Production `unwrap()` and `expect()` calls were removed. Native callback-state
  invariant failures abort rather than initiating a panic at the C boundary;
  ordinary user callback panics retain their documented containment policy.
- Canonical procedures in `docs/rust.md`, package safety analysis in
  `rust/vmnl-net/docs/safety.md`, and README navigation. CI follows the applicable
  completion-check order. No release or publication automation was added.

The network-specific `Error(u32)` contract, all 31 C signatures and the static
CMake integration remain intact. Graphics dependencies and graphics-specific
error variants are not introduced. No dependency was added or upgraded.

### Files changed by this review

Added:

- `docs/rust.md`
- `rust/vmnl-net/src/buffer/data.rs`
- `rust/vmnl-net/src/buffer/prepared.rs`
- `rust/vmnl-net/src/context/callback.rs`
- `rust/vmnl-net/src/context/registry.rs`
- `rust/vmnl-net/src/context/tests.rs`

Moved and updated: `rust/vmnl-net/SAFETY.md` to
`rust/vmnl-net/docs/safety.md`.

Updated:

- `Cargo.toml`, `rust/vmnl-net/Cargo.toml`
- `.github/workflows/rust.yml`
- `README.md`, `CONTRIBUTING.md`, `rust/README.md`, `rust/REPORT.md`
- `rust/vmnl-net/README.md`, `rust/vmnl-net-sys/README.md`
- `rust/vmnl-net-sys/build.rs`, `rust/vmnl-net-sys/src/lib.rs`
- `rust/vmnl-net-sys/tools/generate_bindings.rs`, `rust/vmnl-net-sys/tests/abi.rs`
- `rust/vmnl-net/src/lib.rs`, `allocator.rs`, `error.rs`, `time.rs`, `version.rs`
- `rust/vmnl-net/src/buffer/mod.rs`
- `rust/vmnl-net/src/context/mod.rs`, `rust/vmnl-net/src/context/timer.rs`
- `rust/vmnl-net/benches/chunked_traversal.rs`
- `rust/vmnl-net/tests/allocator.rs`, `buffers.rs`, `foundations.rs`, `timers.rs`

### Current validation

On Linux x86_64 with Rust 1.93.1, the following checks passed in the applicable
graphics workflow order (Cargo commands also used `--offline`):

```sh
cargo build --workspace --all-targets --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo test --workspace --doc --locked
RUSTDOCFLAGS='-D warnings' cargo doc --workspace --all-features --no-deps --locked
cargo run -p vmnl-net-sys --features generate-bindings --bin generate-bindings --locked -- --check
cargo test --workspace --lib --locked
cargo test -p vmnl-net-sys --test abi --locked
cargo test -p vmnl-net --test allocator --test buffers --test foundations --test timers --locked
```

Results: 2 internal unit tests, 3 ABI tests, 24 API integration tests and 11
doctests passed, including 9 compile-fail contracts: 40 Rust tests in total.
Binding regeneration matches the versioned output exactly. The complete workspace
also passed `cargo +1.85.0 test --workspace --locked --offline`.
`CARGO_NET_OFFLINE=true python3 rust/tools/verify_packages.py` successfully built
and tested both extracted archives outside the checkout.

The sibling workspace's root manifest and Justfile contain preexisting merge
conflict markers. They were left untouched. This repository uses equivalent
Cargo checks directly; the sibling API-book, GLFW, smoke-application and GPU
checks do not apply to these headless crates.

An additional native ASan/UBSan run was attempted with Clang 23.1.5, then GCC
16.2.1. Both stopped at CMake's compiler probe because the host sanitizer runtime
libraries are missing (Clang `libclang_rt.asan*.a`; GCC linker references to
`libasan.so.8.0.0` and `libubsan.so.1.0.0`). No package was installed and no
sanitizer success is claimed for this review. The earlier sanitizer and native
regression results above remain historical. Windows, macOS and aarch64 execution
still require the configured CI runners. No new benchmark measurement was made.

### Vérification de l’intégrité des sources C

SHA-256 comparison against this review's initial snapshot confirms that all 159
native files (133 `.c`, 17 `.h`, 9 `.cpp`) are byte-for-byte unchanged. Git reports
no native additions, modifications, deletions or renames. Generated native build
artifacts remain in build output directories. The generated Rust bindings and
`Cargo.lock` are also byte-for-byte unchanged. `git diff --check` passed.
